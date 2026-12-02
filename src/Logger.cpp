/*
 * logger.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: Vinod Malviya
 */


#include "Logger.h"
#include <iostream>

Logger::Logger(const std::string& filename, LogLevel level) 
    : running(true), currentLevel(level) {
    logFile.open(filename, std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "Failed to open log file: " << filename << std::endl;
    }
    
    // Start the logger thread
    loggerThread = std::thread(&Logger::processLogQueue, this);
}

Logger::~Logger() {
    shutdown();
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return ss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < currentLevel) return;
    
    std::string timestamp = getCurrentTimestamp();
    
    // Push message to queue for processing by logger thread
    {
        std::lock_guard<std::mutex> lock(queueMutex);
        logQueue.emplace(level, message, timestamp);
    }
    queueCondition.notify_one();
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warn(const std::string& message) {
    log(LogLevel::WARN, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERR, message);
}

void Logger::processLogQueue() {
    while (running.load()) {
        std::unique_lock<std::mutex> lock(queueMutex);
        
        // Wait for messages in queue or shutdown signal
        queueCondition.wait(lock, [this] { 
            return !logQueue.empty() || !running.load(); 
        });
        
        // Process all available messages
        while (!logQueue.empty()) {
            LogMessage msg = logQueue.front();
            logQueue.pop();
            lock.unlock(); // Release lock while writing
            
            std::string logEntry = "[" + msg.timestamp + "] [" + 
                                  levelToString(msg.level) + "] " + msg.message;
            
            // Log to file
            if (logFile.is_open()) {
                logFile << logEntry << std::endl;
                logFile.flush();
            }
            
            // Also log to console
            std::cout << logEntry << std::endl;
            
            lock.lock(); // Re-acquire lock for next iteration
        }
    }
    
    // Process any remaining messages before shutdown
    std::lock_guard<std::mutex> lock(queueMutex);
    while (!logQueue.empty()) {
        LogMessage msg = logQueue.front();
        logQueue.pop();
        
        std::string logEntry = "[" + msg.timestamp + "] [" + 
                              levelToString(msg.level) + "] " + msg.message;
        
        if (logFile.is_open()) {
            logFile << logEntry << std::endl;
            logFile.flush();
        }
        std::cout << logEntry << std::endl;
    }
}

void Logger::shutdown() {
    if (running.load()) {
        running.store(false);
        queueCondition.notify_all();
        
        if (loggerThread.joinable()) {
            loggerThread.join();
        }
        
        if (logFile.is_open()) {
            logFile.close();
        }
    }
}

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

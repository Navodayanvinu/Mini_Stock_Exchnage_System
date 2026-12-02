#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#include <mutex>
#include <sstream>
#include <chrono>
#include <iomanip>
#include <queue>
#include <thread>
#include <condition_variable>
#include <atomic>

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERR = 3   // renamed to avoid conflict
};


struct LogMessage {
    LogLevel level;
    std::string message;
    std::string timestamp;
    
    LogMessage(LogLevel l, const std::string& msg, const std::string& ts)
        : level(l), message(msg), timestamp(ts) {}
};

class Logger {
private:
    std::ofstream logFile;
    std::queue<LogMessage> logQueue;
    std::mutex queueMutex;
    std::condition_variable queueCondition;
    std::thread loggerThread;
    std::atomic<bool> running;
    LogLevel currentLevel;
    
    // Private constructor and destructor for singleton
    Logger(const std::string& filename = "trading_engine.log", LogLevel level = LogLevel::INFO);
    ~Logger();

    // Delete copy constructor and assignment operator
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::string getCurrentTimestamp();
    std::string levelToString(LogLevel level);
    void processLogQueue(); // Thread function to process log queue

public:
    
    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warn(const std::string& message);
    void error(const std::string& message);
    
    void shutdown(); // Graceful shutdown
    
    static Logger& getInstance();
};

// Convenience macros
#define LOG_DEBUG(msg) Logger::getInstance().debug(msg)
#define LOG_INFO(msg) Logger::getInstance().info(msg)
#define LOG_WARN(msg) Logger::getInstance().warn(msg)
#define LOG_ERROR(msg) Logger::getInstance().error(msg)

#endif // LOGGER_H

//============================================================================
// Name        : miniExchnageProject.cpp
// Author      : Vinod Malviya
// Version     :
// Copyright   : Your copyright notice
// Description : C++17 Real-Time Order Matching & Market Data Engine
//============================================================================

#include <iostream>
#include <chrono>
#include <signal.h>
#include "OrderGenerator.h"
#include "OrderMatchingEngine.h"
#include "LockFreeQueue.h"
#include "IMulticaster.h"
#include "Publisher.h"
#include "Logger.h"

// Global flag for graceful shutdown
std::atomic<bool> shutdownRequested(false);

void signalHandler(int signal) {
    std::cout << "\nShutdown signal received (" << signal << ")" << std::endl;
    shutdownRequested.store(true);
}

void printStatistics(const OrderGenerator& generator, const OrderMatchingEngine& engine, const Publisher& publisher) {
    std::cout << "\n=== Trading Engine Statistics ===" << std::endl;
    std::cout << "Generated Orders:   " << generator.getGeneratedOrdersCount() << std::endl;
    std::cout << "Processed Orders:   " << engine.getProcessedOrdersCount() << std::endl;
    std::cout << "Executed Trades:    " << engine.getExecutedTradesCount() << std::endl;
    std::cout << "Published Messages: " << publisher.getPublishedMessagesCount() << std::endl;
    std::cout << "Current Seq Num:    " << generator.getSequenceNumber() << std::endl;
    std::cout << "===================================" << std::endl;
}

int main() {
    // Set up signal handlers for graceful shutdown
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    LOG_INFO("Starting Stock Market Order Matching Engine");

    try {
        // Initialize components
        LockFreeQueue<Order> orderQueue;
        LockFreeQueue<MulticastMessage> publishQueue;

        OrderGenerator generator(&orderQueue, 100); // Support 100 securities
        OrderMatchingEngine engine(&orderQueue, &publishQueue);
        Publisher publisher(&publishQueue, "239.255.255.250", 12345);

        // Connect generator and engine for order removal notifications
        engine.setOrderGenerator(&generator);

        // Start the engines
        LOG_INFO("Starting publisher...");
        publisher.start();

        LOG_INFO("Starting order matching engine...");
        engine.start();

        LOG_INFO("Starting order generator...");
        generator.start();

        LOG_INFO("Trading engine is running. Press Ctrl+C to stop.");
        LOG_INFO("UDP multicast address: 239.255.255.250:12345");

        // Main loop - print statistics every 10 seconds
        auto lastStatsTime = std::chrono::steady_clock::now();
        const auto statsInterval = std::chrono::seconds(10);

        while (!shutdownRequested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));

            auto now = std::chrono::steady_clock::now();
            if (now - lastStatsTime >= statsInterval) {
                printStatistics(generator, engine, publisher);
                lastStatsTime = now;
            }
        }

        // Graceful shutdown
        LOG_INFO("Initiating graceful shutdown...");

        generator.stop();
        LOG_INFO("Order generator stopped");

        // Allow some time for remaining orders to be processed
        std::this_thread::sleep_for(std::chrono::seconds(2));

        engine.stop();
        LOG_INFO("Order matching engine stopped");

        // Allow some time for remaining messages to be published
        std::this_thread::sleep_for(std::chrono::seconds(1));

        publisher.stop();
        LOG_INFO("Publisher stopped");

        // Print final statistics
        printStatistics(generator, engine, publisher);

        LOG_INFO("Trading engine shutdown complete");

    } catch (const std::exception& e) {
        LOG_ERROR("Fatal error: " + std::string(e.what()));
        return 1;
    }

    return 0;
}

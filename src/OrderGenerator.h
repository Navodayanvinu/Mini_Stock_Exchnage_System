/*
 * OrderGenerator.h
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */

#ifndef ORDERGENERATOR_H_
#define ORDERGENERATOR_H_


#include <thread>
#include <atomic>
#include <random>
#include <chrono>
#include <mutex>
#include "Order.h"
#include "LockFreeQueue.h"

class OrderGenerator {
private:
    std::thread generatorThread;
    std::atomic<bool> running;
    std::atomic<uint64_t> sequenceNumber;
    std::atomic<uint64_t> orderIdCounter;
    
    LockFreeQueue<Order>* orderQueue;
    
    // Random number generation
    std::mt19937 rng;
    std::uniform_int_distribution<uint32_t> securityDist;
    std::uniform_int_distribution<int> orderTypeDist;
    std::uniform_int_distribution<int> sideDist;
    std::uniform_real_distribution<double> priceDist;
    std::uniform_int_distribution<uint64_t> quantityDist;
    std::uniform_int_distribution<int> delayDist;
    
    // Order management
    struct ActiveOrder {
        uint64_t orderId;
        uint32_t securityNumber;
        uint64_t timestamp;
        
        ActiveOrder(uint64_t id, uint32_t sec, uint64_t ts) 
            : orderId(id), securityNumber(sec), timestamp(ts) {}
    };
    
    std::vector<ActiveOrder> activeOrders; // For modify/cancel operations
    std::mutex activeOrdersMutex;
    
    void cleanOldOrders(); // Remove orders older than threshold
    
    void generatorLoop();
    Order createNewOrder();
    Order createModifyOrder();
    Order createCancelOrder();
    uint64_t getCurrentTimestamp();

public:
    OrderGenerator(LockFreeQueue<Order>* queue, uint32_t maxSecurities = 100);
    ~OrderGenerator();
    
    void start();
    void stop();
    bool isRunning() const;
    
    uint64_t getSequenceNumber() const;
    uint64_t getGeneratedOrdersCount() const;
    
    // Callback for order removal notification from OrderMatchingEngine
    void onOrderRemoved(uint64_t orderId);
};

#endif /* ORDERGENERATOR_H_ */

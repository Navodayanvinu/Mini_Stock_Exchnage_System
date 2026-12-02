/*
 * OrderGenerator.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */



#include "OrderGenerator.h"
#include "Logger.h"
#include <algorithm>

OrderGenerator::OrderGenerator(LockFreeQueue<Order>* queue, uint32_t maxSecurities)
    : running(false), sequenceNumber(0), orderIdCounter(1000), orderQueue(queue),
      rng(std::chrono::steady_clock::now().time_since_epoch().count()),
      securityDist(1, maxSecurities),
      orderTypeDist(1, 3), // NEW_ORDER, MODIFY_ORDER, CANCEL_ORDER
      sideDist(1, 2), // BUY, SELL
      priceDist(50.0, 500.0),
      quantityDist(100, 10000),
      delayDist(10, 100) // milliseconds
{
    LOG_INFO("OrderGenerator initialized for " + std::to_string(maxSecurities) + " securities");
}

OrderGenerator::~OrderGenerator() {
    stop();
}

void OrderGenerator::start() {
    if (running.load()) {
        LOG_WARN("OrderGenerator already running");
        return;
    }
    
    running.store(true);
    generatorThread = std::thread(&OrderGenerator::generatorLoop, this);
    LOG_INFO("OrderGenerator started");
}

void OrderGenerator::stop() {
    if (!running.load()) {
        return;
    }
    
    running.store(false);
    if (generatorThread.joinable()) {
        generatorThread.join();
    }
    LOG_INFO("OrderGenerator stopped");
}

bool OrderGenerator::isRunning() const {
    return running.load();
}

uint64_t OrderGenerator::getSequenceNumber() const {
    return sequenceNumber.load();
}

uint64_t OrderGenerator::getGeneratedOrdersCount() const {
    return orderIdCounter.load() - 1000; // Starting counter was 1000
}

void OrderGenerator::generatorLoop() {
    LOG_INFO("Order generation loop started");
    
    while (running.load()) {
        try {
            Order order;
            
            // 70% new orders, 20% modifications, 10% cancellations
            int orderTypeChoice = orderTypeDist(rng);
            
            std::lock_guard<std::mutex> lock(activeOrdersMutex);
            
            // Clean old orders periodically (orders older than 10 seconds)
            cleanOldOrders();
            
            if (orderTypeChoice == 1 || activeOrders.empty()) {
                // Create new order
                order = createNewOrder();
                activeOrders.emplace_back(order.orderId, order.header.securityNumber, order.timestamp);
            } else if (orderTypeChoice == 2 && !activeOrders.empty()) {
                // Modify existing order
                order = createModifyOrder();
            } else if (orderTypeChoice == 3 && !activeOrders.empty()) {
                // Cancel existing order
                order = createCancelOrder();
            } else {
                // Fallback to new order
                order = createNewOrder();
                activeOrders.emplace_back(order.orderId, order.header.securityNumber, order.timestamp);
            }
            
            // Push order to queue
            orderQueue->push(order);
            
            // Log order generation
            std::string orderTypeStr;
            switch (order.header.orderType) {
                case OrderType::NEW_ORDER: orderTypeStr = "NEW"; break;
                case OrderType::MODIFY_ORDER: orderTypeStr = "MODIFY"; break;
                case OrderType::CANCEL_ORDER: orderTypeStr = "CANCEL"; break;
            }
            
            LOG_DEBUG("Generated " + orderTypeStr + " order: ID=" + 
                     std::to_string(order.orderId) + ", Security=" + 
                     std::to_string(order.header.securityNumber) + 
                     ", Price=" + std::to_string(order.price) + 
                     ", Qty=" + std::to_string(order.quantity));
            
        } catch (const std::exception& e) {
            LOG_ERROR("Error in order generation loop: " + std::string(e.what()));
        }
        
        // Random delay between orders
        int delay = delayDist(rng);
        std::this_thread::sleep_for(std::chrono::milliseconds(delay));
    }
    
    LOG_INFO("Order generation loop ended");
}

Order OrderGenerator::createNewOrder() {
    Order order;
    order.header.orderType = OrderType::NEW_ORDER;
    order.header.seqNum = sequenceNumber.fetch_add(1);
    order.header.securityNumber = securityDist(rng);
    order.header.orderBodyLength = sizeof(Order) - sizeof(OrderHeader);
    
    order.orderId = orderIdCounter.fetch_add(1);
    order.side = static_cast<OrderSide>(sideDist(rng));
    order.price = priceDist(rng);
    order.quantity = quantityDist(rng);
    order.timestamp = getCurrentTimestamp();
    
    return order;
}

Order OrderGenerator::createModifyOrder() {
    Order order;
    order.header.orderType = OrderType::MODIFY_ORDER;
    order.header.seqNum = sequenceNumber.fetch_add(1);
    order.header.orderBodyLength = sizeof(Order) - sizeof(OrderHeader);
    
    // Select random active order to modify
    size_t index = rng() % activeOrders.size();
    const ActiveOrder& activeOrder = activeOrders[index];
    
    order.orderId = activeOrder.orderId;
    order.header.securityNumber = activeOrder.securityNumber; // Use same security as original order
    order.side = static_cast<OrderSide>(sideDist(rng));
    order.price = priceDist(rng);
    order.quantity = quantityDist(rng);
    order.timestamp = getCurrentTimestamp();
    
    return order;
}

Order OrderGenerator::createCancelOrder() {
    Order order;
    order.header.orderType = OrderType::CANCEL_ORDER;
    order.header.seqNum = sequenceNumber.fetch_add(1);
    order.header.orderBodyLength = sizeof(Order) - sizeof(OrderHeader);
    
    // Select random active order to cancel
    size_t index = rng() % activeOrders.size();
    const ActiveOrder& activeOrder = activeOrders[index];
    
    order.orderId = activeOrder.orderId;
    order.header.securityNumber = activeOrder.securityNumber; // Use same security as original order
    
    // Remove from active orders
    activeOrders.erase(activeOrders.begin() + index);
    
    order.side = OrderSide::BUY; // Not relevant for cancel
    order.price = 0.0;
    order.quantity = 0;
    order.timestamp = getCurrentTimestamp();
    
    return order;
}

uint64_t OrderGenerator::getCurrentTimestamp() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

void OrderGenerator::cleanOldOrders() {
    uint64_t currentTime = getCurrentTimestamp();
    const uint64_t maxAge = 5000; // 5 seconds in milliseconds (reduced from 10)
    
    activeOrders.erase(
        std::remove_if(activeOrders.begin(), activeOrders.end(),
            [currentTime, maxAge](const ActiveOrder& order) {
                return (currentTime - order.timestamp) > maxAge;
            }),
        activeOrders.end()
    );
}

void OrderGenerator::onOrderRemoved(uint64_t orderId) {
    std::lock_guard<std::mutex> lock(activeOrdersMutex);
    activeOrders.erase(
        std::remove_if(activeOrders.begin(), activeOrders.end(),
            [orderId](const ActiveOrder& order) {
                return order.orderId == orderId;
            }),
        activeOrders.end()
    );
}


#ifndef ORDERMATCHINGENGINE_H
#define ORDERMATCHINGENGINE_H

#include <thread>
#include <atomic>
#include <unordered_map>
#include <map>
#include <list>
#include <mutex>
#include <vector>
#include "Order.h"
#include "LockFreeQueue.h"
//#include "UDPMulticaster.h"

struct OrderBookLevel {
    double price;
    uint64_t totalQuantity;
    std::list<Order> orders;

    OrderBookLevel() : price(0.0), totalQuantity(0) {}
    OrderBookLevel(double p) : price(p), totalQuantity(0) {}
};

struct OrderBook {
    std::map<double, OrderBookLevel, std::greater<double>> buyLevels;  // Highest price first
    std::map<double, OrderBookLevel, std::less<double>> sellLevels;    // Lowest price first
    std::unordered_map<uint64_t, std::pair<double, OrderSide>> orderIndex; // orderId -> (price, side)
    
    void addOrder(const Order& order);
    bool removeOrder(uint64_t orderId);
    bool modifyOrder(const Order& order);
    std::vector<TradeMessage> matchOrders(uint64_t& tradeIdCounter);
};

// Forward declaration
class OrderGenerator;

class OrderMatchingEngine {
private:
    std::thread matchingThread;
    std::atomic<bool> running;
    std::atomic<uint64_t> tradeIdCounter;
    
    LockFreeQueue<Order>* orderQueue;
    LockFreeQueue<MulticastMessage>* publishQueue; // For publishing messages
    OrderGenerator* orderGenerator; // For order removal notifications
    
    // Order books for each security (thread-safe access via matching thread only)
    std::unordered_map<uint32_t, OrderBook> orderBooks;
    
    // Statistics
    std::atomic<uint64_t> processedOrders;
    std::atomic<uint64_t> executedTrades;
    
    void matchingLoop();
    void processOrder(const Order& order);
    void processNewOrder(const Order& order);
    void processModifyOrder(const Order& order);
    void processCancelOrder(const Order& order);
    
public:
    OrderMatchingEngine(LockFreeQueue<Order>* queue, LockFreeQueue<MulticastMessage>* pubQueue);
    ~OrderMatchingEngine();
    
    void setOrderGenerator(OrderGenerator* generator);
    
    void start();
    void stop();
    bool isRunning() const;
    
    uint64_t getProcessedOrdersCount() const;
    uint64_t getExecutedTradesCount() const;
    
    // Get order book snapshot (for debugging/monitoring)
    OrderBook getOrderBookSnapshot(uint32_t securityNumber) const;
};

#endif // ORDERMATCHINGENGINE_H

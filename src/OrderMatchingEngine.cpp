#include "OrderMatchingEngine.h"
#include "OrderGenerator.h"
#include "Logger.h"
#include <algorithm>

void OrderBook::addOrder(const Order& order) {
    if (order.side == OrderSide::BUY) {
        auto& level = buyLevels[order.price];
        if (level.price == 0.0) { // New level
            level.price = order.price;
        }
        level.orders.push_back(order);
        level.totalQuantity += order.quantity;
    } else {
        auto& level = sellLevels[order.price];
        if (level.price == 0.0) { // New level
            level.price = order.price;
        }
        level.orders.push_back(order);
        level.totalQuantity += order.quantity;
    }
    
    orderIndex[order.orderId] = {order.price, order.side};
}

bool OrderBook::removeOrder(uint64_t orderId) {
    auto it = orderIndex.find(orderId);
    if (it == orderIndex.end()) {
        return false;
    }
    
    double price = it->second.first;
    OrderSide side = it->second.second;
    orderIndex.erase(it);
    
    if (side == OrderSide::BUY) {
        auto levelIt = buyLevels.find(price);
        if (levelIt != buyLevels.end()) {
            auto& orders = levelIt->second.orders;
            auto orderIt = std::find_if(orders.begin(), orders.end(),
                [orderId](const Order& o) { return o.orderId == orderId; });
            
            if (orderIt != orders.end()) {
                levelIt->second.totalQuantity -= orderIt->quantity;
                orders.erase(orderIt);
                
                if (orders.empty()) {
                    buyLevels.erase(levelIt);
                }
                return true;
            }
        }
    } else {
        auto levelIt = sellLevels.find(price);
        if (levelIt != sellLevels.end()) {
            auto& orders = levelIt->second.orders;
            auto orderIt = std::find_if(orders.begin(), orders.end(),
                [orderId](const Order& o) { return o.orderId == orderId; });
            
            if (orderIt != orders.end()) {
                levelIt->second.totalQuantity -= orderIt->quantity;
                orders.erase(orderIt);
                
                if (orders.empty()) {
                    sellLevels.erase(levelIt);
                }
                return true;
            }
        }
    }
    
    return false;
}

bool OrderBook::modifyOrder(const Order& order) {
    if (removeOrder(order.orderId)) {
        addOrder(order);
        return true;
    }
    return false;
}

std::vector<TradeMessage> OrderBook::matchOrders(uint64_t& tradeIdCounter) {
    std::vector<TradeMessage> trades;
    
    while (!buyLevels.empty() && !sellLevels.empty()) {
        auto bestBuy = buyLevels.begin();
        auto bestSell = sellLevels.begin();
        
        // Check if orders can match (buy price >= sell price)
        if (bestBuy->first < bestSell->first) {
            break; // No match possible
        }
        
        auto& buyLevel = bestBuy->second;
        auto& sellLevel = bestSell->second;
        
        while (!buyLevel.orders.empty() && !sellLevel.orders.empty()) {
            Order& buyOrder = buyLevel.orders.front();
            Order& sellOrder = sellLevel.orders.front();
            
            uint64_t tradeQuantity = std::min(buyOrder.quantity, sellOrder.quantity);
            double tradePrice = (buyOrder.timestamp < sellOrder.timestamp) ? 
                               buyOrder.price : sellOrder.price; // Price-time priority
            
            // Create trade message
            TradeMessage trade;
            trade.tradeId = ++tradeIdCounter;
            trade.buyOrderId = buyOrder.orderId;
            trade.sellOrderId = sellOrder.orderId;
            trade.price = tradePrice;
            trade.quantity = tradeQuantity;
            trade.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            
            trades.push_back(trade);
            
            // Update order quantities
            buyOrder.quantity -= tradeQuantity;
            sellOrder.quantity -= tradeQuantity;
            buyLevel.totalQuantity -= tradeQuantity;
            sellLevel.totalQuantity -= tradeQuantity;
            
            // Remove filled orders and notify OrderGenerator
            if (buyOrder.quantity == 0) {
                orderIndex.erase(buyOrder.orderId);
                buyLevel.orders.pop_front();
            }
            if (sellOrder.quantity == 0) {
                orderIndex.erase(sellOrder.orderId);
                sellLevel.orders.pop_front();
            }
        }
        
        // Remove empty levels
        if (buyLevel.orders.empty()) {
            buyLevels.erase(bestBuy);
        }
        if (sellLevel.orders.empty()) {
            sellLevels.erase(bestSell);
        }
    }
    
    return trades;
}

OrderMatchingEngine::OrderMatchingEngine(LockFreeQueue<Order>* queue, LockFreeQueue<MulticastMessage>* pubQueue)
    : running(false), tradeIdCounter(0), orderQueue(queue), publishQueue(pubQueue),
      orderGenerator(nullptr), processedOrders(0), executedTrades(0) {
    LOG_INFO("OrderMatchingEngine initialized");
}

OrderMatchingEngine::~OrderMatchingEngine() {
    stop();
}

void OrderMatchingEngine::start() {
    if (running.load()) {
        LOG_WARN("OrderMatchingEngine already running");
        return;
    }
    
    running.store(true);
    matchingThread = std::thread(&OrderMatchingEngine::matchingLoop, this);
    LOG_INFO("OrderMatchingEngine started");
}

void OrderMatchingEngine::stop() {
    if (!running.load()) {
        return;
    }
    
    running.store(false);
    if (matchingThread.joinable()) {
        matchingThread.join();
    }
    LOG_INFO("OrderMatchingEngine stopped");
}

bool OrderMatchingEngine::isRunning() const {
    return running.load();
}

uint64_t OrderMatchingEngine::getProcessedOrdersCount() const {
    return processedOrders.load();
}

uint64_t OrderMatchingEngine::getExecutedTradesCount() const {
    return executedTrades.load();
}

void OrderMatchingEngine::matchingLoop() {
    LOG_INFO("Order matching loop started");
    
    while (running.load()) {
        Order order;
        if (orderQueue->pop(order)) {
            try {
                processOrder(order);
                processedOrders.fetch_add(1);
            } catch (const std::exception& e) {
                LOG_ERROR("Error processing order " + std::to_string(order.orderId) + 
                         ": " + std::string(e.what()));
            }
        } else {
            // No orders available, sleep briefly
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
    }
    
    LOG_INFO("Order matching loop ended");
}

void OrderMatchingEngine::processOrder(const Order& order) {
    std::string orderTypeStr;
    switch (order.header.orderType) {
        case OrderType::NEW_ORDER:
            orderTypeStr = "NEW";
            processNewOrder(order);
            break;
        case OrderType::MODIFY_ORDER:
            orderTypeStr = "MODIFY";
            processModifyOrder(order);
            break;
        case OrderType::CANCEL_ORDER:
            orderTypeStr = "CANCEL";
            processCancelOrder(order);
            break;
    }
    
    LOG_DEBUG("Processed " + orderTypeStr + " order: ID=" + 
             std::to_string(order.orderId) + ", Security=" + 
             std::to_string(order.header.securityNumber));
    LOG_INFO("MatchingEngine processed: " + orderTypeStr + " order ID=" + 
             std::to_string(order.orderId) + " for Security=" + 
             std::to_string(order.header.securityNumber));
}

void OrderMatchingEngine::processNewOrder(const Order& order) {
    uint32_t securityNum = order.header.securityNumber;
    auto& orderBook = orderBooks[securityNum];
    
    // Add order to book
    orderBook.addOrder(order);
    
    // Try to match orders
    uint64_t currentTradeId = tradeIdCounter.load();
    auto trades = orderBook.matchOrders(currentTradeId);
    tradeIdCounter.store(currentTradeId);
    
    // Send multicast updates via publisher queue
    if (trades.empty()) {
        // No trades, send order update
        MulticastMessage message;
        message.messageType = static_cast<MessageType>(order.header.orderType);
        message.securityNumber = order.header.securityNumber;
        message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        memcpy(message.data, &order, sizeof(Order));
        message.dataLength = sizeof(Order);
        
        publishQueue->push(message);
        LOG_INFO("MatchingEngine queued ORDER_UPDATE (new order) for Security=" + 
                 std::to_string(order.header.securityNumber) + ", OrderID=" + 
                 std::to_string(order.orderId));
    } else {
        // Trades occurred, send trade messages and notify filled orders
        for (const auto& trade : trades) {
            TradeMessage tradeMsg = trade;
            tradeMsg.securityNumber = securityNum;
            
            MulticastMessage message;
            message.messageType = MessageType::TRADE_MESSAGE;
            message.securityNumber = securityNum;
            message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            
            memcpy(message.data, &tradeMsg, sizeof(TradeMessage));
            message.dataLength = sizeof(TradeMessage);
            
            publishQueue->push(message);
            LOG_INFO("MatchingEngine queued TRADE_MESSAGE for Security=" + 
                     std::to_string(securityNum) + ", TradeID=" + 
                     std::to_string(trade.tradeId));
            executedTrades.fetch_add(1);
            
            // Notify OrderGenerator about filled orders
            if (orderGenerator) {
                orderGenerator->onOrderRemoved(trade.buyOrderId);
                orderGenerator->onOrderRemoved(trade.sellOrderId);
            }
            
            LOG_INFO("Trade executed: ID=" + std::to_string(trade.tradeId) + 
                    ", Security=" + std::to_string(securityNum) +
                    ", Price=" + std::to_string(trade.price) + 
                    ", Qty=" + std::to_string(trade.quantity));
        }
    }
}

void OrderMatchingEngine::processModifyOrder(const Order& order) {
    uint32_t securityNum = order.header.securityNumber;
    auto& orderBook = orderBooks[securityNum];
    
    if (orderBook.modifyOrder(order)) {
        // Try to match after modification
        uint64_t currentTradeId = tradeIdCounter.load();
        auto trades = orderBook.matchOrders(currentTradeId);
        tradeIdCounter.store(currentTradeId);
        
        if (trades.empty()) {
            // No trades, send order update
            MulticastMessage message;
            message.messageType = static_cast<MessageType>(order.header.orderType);
            message.securityNumber = order.header.securityNumber;
            message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            
            memcpy(message.data, &order, sizeof(Order));
            message.dataLength = sizeof(Order);
            
            publishQueue->push(message);
            LOG_INFO("MatchingEngine queued ORDER_UPDATE (modify order) for Security=" + 
                     std::to_string(order.header.securityNumber) + ", OrderID=" + 
                     std::to_string(order.orderId));
        } else {
            // Trades occurred, send trade messages and notify filled orders
            for (const auto& trade : trades) {
                TradeMessage tradeMsg = trade;
                tradeMsg.securityNumber = securityNum;
                
                MulticastMessage message;
                message.messageType = MessageType::TRADE_MESSAGE;
                message.securityNumber = securityNum;
                message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::system_clock::now().time_since_epoch()).count();
                
                memcpy(message.data, &tradeMsg, sizeof(TradeMessage));
                message.dataLength = sizeof(TradeMessage);
                
                publishQueue->push(message);
                executedTrades.fetch_add(1);
                
                // Notify OrderGenerator about filled orders
                if (orderGenerator) {
                    orderGenerator->onOrderRemoved(trade.buyOrderId);
                    orderGenerator->onOrderRemoved(trade.sellOrderId);
                }
            }
        }
        
        LOG_DEBUG("Modified order: ID=" + std::to_string(order.orderId));
    } else {
        LOG_WARN("Failed to modify order: ID=" + std::to_string(order.orderId) + 
                " (order not found)");
    }
}

void OrderMatchingEngine::processCancelOrder(const Order& order) {
    uint32_t securityNum = order.header.securityNumber;
    auto& orderBook = orderBooks[securityNum];
    
    if (orderBook.removeOrder(order.orderId)) {
        // Notify OrderGenerator that order was removed
        if (orderGenerator) {
            orderGenerator->onOrderRemoved(order.orderId);
        }
        
        // Send cancel update via publisher queue
        MulticastMessage message;
        message.messageType = static_cast<MessageType>(order.header.orderType);
        message.securityNumber = order.header.securityNumber;
        message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        memcpy(message.data, &order, sizeof(Order));
        message.dataLength = sizeof(Order);
        
        publishQueue->push(message);
        LOG_INFO("MatchingEngine queued ORDER_UPDATE (cancel order) for Security=" + 
                 std::to_string(order.header.securityNumber) + ", OrderID=" + 
                 std::to_string(order.orderId));
        LOG_DEBUG("Cancelled order: ID=" + std::to_string(order.orderId));
    } else {
        LOG_WARN("Failed to cancel order: ID=" + std::to_string(order.orderId) + 
                " (order not found)");
    }
}

void OrderMatchingEngine::setOrderGenerator(OrderGenerator* generator) {
    orderGenerator = generator;
}

OrderBook OrderMatchingEngine::getOrderBookSnapshot(uint32_t securityNumber) const {
    auto it = orderBooks.find(securityNumber);
    if (it != orderBooks.end()) {
        return it->second;
    }
    return OrderBook(); // Return empty order book
}

#ifndef ORDER_H
#define ORDER_H

#include <string>
#include <atomic>
#include <cstdint>
#include <cstring>

enum class OrderType {
    NEW_ORDER = 1,
    MODIFY_ORDER = 2,
    CANCEL_ORDER = 3
};

enum class OrderSide {
    BUY = 1,
    SELL = 2
};

enum class MessageType {
    NEW_ORDER = 1,
    MODIFY_ORDER = 2,
    CANCEL_ORDER = 3,
    TRADE_MESSAGE = 4
};

struct OrderHeader {
    OrderType orderType;
    uint32_t orderBodyLength;
    uint64_t seqNum;
    uint32_t securityNumber;
    
    OrderHeader() : orderType(OrderType::NEW_ORDER), orderBodyLength(0), seqNum(0), securityNumber(0) {}
};

struct Order {
    OrderHeader header;
    uint64_t orderId;
    OrderSide side;
    double price;
    uint64_t quantity;
    uint64_t timestamp;
    
    Order() : orderId(0), side(OrderSide::BUY), price(0.0), quantity(0), timestamp(0) {}
};

struct TradeMessage {
    uint64_t tradeId;
    uint32_t securityNumber;
    uint64_t buyOrderId;
    uint64_t sellOrderId;
    double price;
    uint64_t quantity;
    uint64_t timestamp;
    
    TradeMessage() : tradeId(0), securityNumber(0), buyOrderId(0), sellOrderId(0), 
                     price(0.0), quantity(0), timestamp(0) {}
};

struct MulticastMessage {
    MessageType messageType;
    uint32_t securityNumber;
    uint64_t timestamp;
    uint32_t dataLength;
    char data[1024]; // Flexible data payload
    
    MulticastMessage() : messageType(MessageType::NEW_ORDER), securityNumber(0),
                        timestamp(0), dataLength(0) {
        memset(data, 0, sizeof(data));
    }
};

#endif // ORDER_H

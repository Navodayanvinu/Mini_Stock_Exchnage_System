/*
 * IMulticaster.h
 *
 *  Created on: 23-Aug-2026
 *      Author: Vinod Malviya
 */

#ifndef IMULTICASTER_H_
#define IMULTICASTER_H_



#include <string>
#include <memory>
#include "Order.h"

// Abstract base class for multicast implementations
class IMulticaster {
public:
    virtual ~IMulticaster() = default;

    // Pure virtual functions that must be implemented by derived classes
    virtual bool initialize() = 0;
    virtual void cleanup() = 0;

    virtual bool sendOrderUpdate(const Order& order) = 0;
    virtual bool sendTradeMessage(const TradeMessage& trade) = 0;
    virtual bool sendMessage(const MulticastMessage& message) = 0;

    // Factory method to create platform-specific implementation
    static std::unique_ptr<IMulticaster> create(const std::string& ip = "239.255.255.250", int port = 12345);
};




#endif /* IMULTICASTER_H_ */

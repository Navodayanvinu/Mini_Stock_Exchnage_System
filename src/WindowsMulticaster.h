/*
 * WindowsMulticaster.h
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod malviya
 */

#ifndef WINDOWSMULTICASTER_H_
#define WINDOWSMULTICASTER_H_



#include "IMulticaster.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#endif

class WindowsMulticaster : public IMulticaster {
private:
#ifdef _WIN32
    SOCKET sockfd;
    struct sockaddr_in multicastAddr;
#endif
    std::string multicastIP;
    int multicastPort;
    bool initialized;
    bool wsaInitialized;

public:
    WindowsMulticaster(const std::string& ip = "239.255.255.250", int port = 12345);
    virtual ~WindowsMulticaster();

    // Implement virtual functions from IMulticaster
    virtual bool initialize() override;
    virtual void cleanup() override;

    virtual bool sendOrderUpdate(const Order& order) override;
    virtual bool sendTradeMessage(const TradeMessage& trade) override;
    virtual bool sendMessage(const MulticastMessage& message) override;

private:
    bool sendData(const void* data, size_t size);
};




#endif /* WINDOWSMULTICASTER_H_ */

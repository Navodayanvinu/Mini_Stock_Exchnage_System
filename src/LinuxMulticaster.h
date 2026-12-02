#ifndef LINUXMULTICASTER_H
#define LINUXMULTICASTER_H



#include "IMulticaster.h"

// Only define LinuxMulticaster on non-Windows platforms
#ifndef _WIN32

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

class LinuxMulticaster : public IMulticaster {
private:
    int sockfd;
    struct sockaddr_in multicastAddr;
    std::string multicastIP;
    int multicastPort;
    bool initialized;

public:
    LinuxMulticaster(const std::string& ip = "239.255.255.250", int port = 12345);
    virtual ~LinuxMulticaster();

    // Implement virtual functions from IMulticaster
    virtual bool initialize() override;
    virtual void cleanup() override;

    virtual bool sendOrderUpdate(const Order& order) override;
    virtual bool sendTradeMessage(const TradeMessage& trade) override;
    virtual bool sendMessage(const MulticastMessage& message) override;

private:
    bool sendData(const void* data, size_t size);
};

#endif // _WIN32

#endif // LINUXMULTICASTER_H

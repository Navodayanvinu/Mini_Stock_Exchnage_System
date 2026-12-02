/*
 * LinuxMulticaster.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 *  */



#include "LinuxMulticaster.h"
#include "Logger.h"
#include <unistd.h>
#include <cstring>
#include <chrono>
#include "LinuxMulticaster.h"
#include "Logger.h"
#include <chrono>
#include "LinuxMulticaster.h"
#include "Logger.h"

// Only compile LinuxMulticaster on non-Windows platforms
#ifndef _WIN32

#include <unistd.h>
#include <cstring>
#include <chrono>

LinuxMulticaster::LinuxMulticaster(const std::string& ip, int port)
    : sockfd(-1), multicastIP(ip), multicastPort(port), initialized(false) {
    memset(&multicastAddr, 0, sizeof(multicastAddr));
}

LinuxMulticaster::~LinuxMulticaster() {
    cleanup();
}

bool LinuxMulticaster::initialize() {
    if (initialized) {
        return true;
    }

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        LOG_ERROR("Failed to create UDP socket (Linux)");
        return false;
    }

    // Set up multicast address
    multicastAddr.sin_family = AF_INET;
    multicastAddr.sin_addr.s_addr = inet_addr(multicastIP.c_str());
    multicastAddr.sin_port = htons(multicastPort);

    // Set TTL for multicast
    int ttl = 1;
    if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof(ttl)) < 0) {
        LOG_WARN("Failed to set multicast TTL (Linux)");
    }

    // Disable loopback
    int loopback = 0;
    if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_LOOP, &loopback, sizeof(loopback)) < 0) {
        LOG_WARN("Failed to disable multicast loopback (Linux)");
    }

    initialized = true;
    LOG_INFO("Linux UDP Multicaster initialized for " + multicastIP + ":" + std::to_string(multicastPort));
    return true;
}

void LinuxMulticaster::cleanup() {
    if (sockfd >= 0) {
        close(sockfd);
        sockfd = -1;
    }
    initialized = false;
}

bool LinuxMulticaster::sendOrderUpdate(const Order& order) {
    MulticastMessage message;
    message.messageType = static_cast<MessageType>(order.header.orderType);
    message.securityNumber = order.header.securityNumber;
    message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // Serialize order data
    memcpy(message.data, &order, sizeof(Order));
    message.dataLength = sizeof(Order);

    return sendMessage(message);
}

bool LinuxMulticaster::sendTradeMessage(const TradeMessage& trade) {
    MulticastMessage message;
    message.messageType = MessageType::TRADE_MESSAGE;
    message.securityNumber = trade.securityNumber;
    message.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    // Serialize trade data
    memcpy(message.data, &trade, sizeof(TradeMessage));
    message.dataLength = sizeof(TradeMessage);

    return sendMessage(message);
}

bool LinuxMulticaster::sendMessage(const MulticastMessage& message) {
    if (!initialized) {
        LOG_ERROR("Linux UDP Multicaster not initialized");
        return false;
    }

    return sendData(&message, sizeof(MulticastMessage));
}

bool LinuxMulticaster::sendData(const void* data, size_t size) {
    ssize_t sent = sendto(sockfd, data, size, 0,
                         (struct sockaddr*)&multicastAddr, sizeof(multicastAddr));

    if (sent < 0) {
        LOG_ERROR("Failed to send UDP multicast data (Linux)");
        return false;
    }

    if (static_cast<size_t>(sent) != size) {
        LOG_WARN("Partial UDP multicast send (Linux): " + std::to_string(sent) + "/" + std::to_string(size));
        return false;
    }

    return true;
}

#endif // _WIN32

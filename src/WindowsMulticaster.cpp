/*
 * WindowsMulticaster.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */



#include "WindowsMulticaster.h"
#include "Logger.h"
#include <cstring>
#include <chrono>

WindowsMulticaster::WindowsMulticaster(const std::string& ip, int port)
    : multicastIP(ip), multicastPort(port), initialized(false), wsaInitialized(false) {
#ifdef _WIN32
    sockfd = INVALID_SOCKET;
    memset(&multicastAddr, 0, sizeof(multicastAddr));
#endif
}

WindowsMulticaster::~WindowsMulticaster() {
    cleanup();
}

bool WindowsMulticaster::initialize() {
    if (initialized) {
        return true;
    }

#ifdef _WIN32
    // Initialize Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        LOG_ERROR("WSAStartup failed with error: " + std::to_string(result));
        return false;
    }
    wsaInitialized = true;

    // Create UDP socket
    sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sockfd == INVALID_SOCKET) {
        LOG_ERROR("Failed to create UDP socket (Windows): " + std::to_string(WSAGetLastError()));
        WSACleanup();
        wsaInitialized = false;
        return false;
    }

    // Set up multicast address
    multicastAddr.sin_family = AF_INET;
    multicastAddr.sin_addr.s_addr = inet_addr(multicastIP.c_str());
    multicastAddr.sin_port = htons(multicastPort);

    // Set TTL for multicast
    DWORD ttl = 1;
    if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_TTL, (char*)&ttl, sizeof(ttl)) == SOCKET_ERROR) {
        LOG_WARN("Failed to set multicast TTL (Windows): " + std::to_string(WSAGetLastError()));
    }

    // Disable loopback
    BOOL loopback = FALSE;
    if (setsockopt(sockfd, IPPROTO_IP, IP_MULTICAST_LOOP, (char*)&loopback, sizeof(loopback)) == SOCKET_ERROR) {
        LOG_WARN("Failed to disable multicast loopback (Windows): " + std::to_string(WSAGetLastError()));
    }

    initialized = true;
    LOG_INFO("Windows UDP Multicaster initialized for " + multicastIP + ":" + std::to_string(multicastPort));
    return true;
#else
    LOG_ERROR("Windows Multicaster used on non-Windows platform");
    return false;
#endif
}

void WindowsMulticaster::cleanup() {
#ifdef _WIN32
    if (sockfd != INVALID_SOCKET) {
        closesocket(sockfd);
        sockfd = INVALID_SOCKET;
    }

    if (wsaInitialized) {
        WSACleanup();
        wsaInitialized = false;
    }
#endif
    initialized = false;
}

bool WindowsMulticaster::sendOrderUpdate(const Order& order) {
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

bool WindowsMulticaster::sendTradeMessage(const TradeMessage& trade) {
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

bool WindowsMulticaster::sendMessage(const MulticastMessage& message) {
    if (!initialized) {
        LOG_ERROR("Windows UDP Multicaster not initialized");
        return false;
    }

    return sendData(&message, sizeof(MulticastMessage));
}

bool WindowsMulticaster::sendData(const void* data, size_t size) {
#ifdef _WIN32
    int sent = sendto(sockfd, (const char*)data, (int)size, 0,
                     (struct sockaddr*)&multicastAddr, sizeof(multicastAddr));

    if (sent == SOCKET_ERROR) {
        LOG_ERROR("Failed to send UDP multicast data (Windows): " + std::to_string(WSAGetLastError()));
        return false;
    }

    if (static_cast<size_t>(sent) != size) {
        LOG_WARN("Partial UDP multicast send (Windows): " + std::to_string(sent) + "/" + std::to_string(size));
        return false;
    }

    return true;
#else
    LOG_ERROR("Windows sendData called on non-Windows platform");
    return false;
#endif
}

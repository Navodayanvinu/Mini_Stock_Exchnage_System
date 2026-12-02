/*
 * Publisher.h
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */

#ifndef PUBLISHER_H_
#define PUBLISHER_H_



#include <thread>
#include <atomic>
#include <memory>
#include "Order.h"
#include "LockFreeQueue.h"


#include <thread>
#include <atomic>
#include <memory>
#include "Order.h"
#include "LockFreeQueue.h"

// Forward declarations to avoid platform-specific header issues
class IMulticaster;

class Publisher {
private:
    std::thread publisherThread;
    std::atomic<bool> running;

    LockFreeQueue<MulticastMessage>* messageQueue;
    std::unique_ptr<IMulticaster> multicaster;

    // Statistics
    std::atomic<uint64_t> publishedMessages;

    void publisherLoop();

public:
    Publisher(LockFreeQueue<MulticastMessage>* queue, const std::string& ip = "239.255.255.250", int port = 12345);
    ~Publisher();

    void start();
    void stop();
    bool isRunning() const;

    uint64_t getPublishedMessagesCount() const;
};


#endif /* PUBLISHER_H_ */

/*
 * Publisher.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */

#include "Publisher.h"
#include "Logger.h"

// Platform-specific includes
#ifdef _WIN32
    #include "WindowsMulticaster.h"
#else
    #include "LinuxMulticaster.h"
#endif

Publisher::Publisher(LockFreeQueue<MulticastMessage>* queue, const std::string& ip, int port)
    : running(false), messageQueue(queue), publishedMessages(0) {

    // Automatically detect platform and create appropriate multicaster
#ifdef _WIN32
    LOG_INFO("Detected Windows platform, creating WindowsMulticaster");
    multicaster = std::make_unique<WindowsMulticaster>(ip, port);
#else
    LOG_INFO("Detected Linux/Unix platform, creating LinuxMulticaster");
    multicaster = std::make_unique<LinuxMulticaster>(ip, port);
#endif

    LOG_INFO("Publisher initialized with auto-detected multicaster");
}

Publisher::~Publisher() {
    stop();
}

void Publisher::start() {
    if (running.load()) {
        LOG_WARN("Publisher already running");
        return;
    }

    // Initialize the multicaster
    if (!multicaster->initialize()) {
        LOG_ERROR("Failed to initialize multicaster in Publisher");
        return;
    }

    running.store(true);
    publisherThread = std::thread(&Publisher::publisherLoop, this);
    LOG_INFO("Publisher started");
}

void Publisher::stop() {
    if (!running.load()) {
        return;
    }

    running.store(false);
    if (publisherThread.joinable()) {
        publisherThread.join();
    }
    LOG_INFO("Publisher stopped");
}

bool Publisher::isRunning() const {
    return running.load();
}

uint64_t Publisher::getPublishedMessagesCount() const {
    return publishedMessages.load();
}

void Publisher::publisherLoop() {
    LOG_INFO("Publisher loop started");

    while (running.load()) {
        MulticastMessage message;
        if (messageQueue->pop(message)) {
            try {
                // Send the message via UDP multicast
                if (multicaster->sendMessage(message)) {
                    publishedMessages.fetch_add(1);

                    std::string messageTypeStr;
                    switch (message.messageType) {
                        case MessageType::NEW_ORDER:
                            messageTypeStr = "NEW_ORDER";
                            break;
                        case MessageType::MODIFY_ORDER:
                            messageTypeStr = "MODIFY_ORDER";
                            break;
                        case MessageType::CANCEL_ORDER:
                            messageTypeStr = "CANCEL_ORDER";
                            break;
                        case MessageType::TRADE_MESSAGE:
                            messageTypeStr = "TRADE_MESSAGE";
                            break;
                    }
                    LOG_DEBUG("Published " + messageTypeStr + " for security " +
                             std::to_string(message.securityNumber));
                    LOG_INFO("Publisher sent " + messageTypeStr + " for Security=" +
                             std::to_string(message.securityNumber));
                } else {
                    LOG_ERROR("Failed to send multicast message for security " +
                             std::to_string(message.securityNumber));
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Error in publisher loop: " + std::string(e.what()));
            }
        } else {
            // No messages available, sleep briefly
            std::this_thread::sleep_for(std::chrono::microseconds(50));
        }
    }

    // Process any remaining messages before shutdown
    MulticastMessage message;
    while (messageQueue->pop(message)) {
        multicaster->sendMessage(message);
        publishedMessages.fetch_add(1);
    }

    LOG_INFO("Publisher loop ended");
}

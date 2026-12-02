/*
 * lockFreeQueue.h
 *
 *  Created on: 23-Aug-2026
 *      Author: Vinod Malviya
 */

#ifndef LOCKFREEQUEUE_H_
#define LOCKFREEQUEUE_H_

#include <atomic>
#include <memory>
#include "Order.h"

template<typename T>
class LockFreeQueue {
private:
    struct Node {
        std::atomic<T*> data;
        std::atomic<Node*> next;
        
        Node() : data(nullptr), next(nullptr) {}
    };
    
    std::atomic<Node*> head;
    std::atomic<Node*> tail;

public:
    LockFreeQueue();
    ~LockFreeQueue();
    
    void push(T item);
    bool pop(T& result);
    bool empty() const;
    size_t size() const; // Approximate size
};

// Explicit template instantiation declaration
extern template class LockFreeQueue<Order>;
extern template class LockFreeQueue<MulticastMessage>;





#endif /* LOCKFREEQUEUE_H_ */

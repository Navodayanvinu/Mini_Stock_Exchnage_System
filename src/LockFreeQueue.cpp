/*
 * lockFreeQueue.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: vinod Malviya
 */



#include "LockFreeQueue.h"

#include "Logger.h"

template<typename T>
LockFreeQueue<T>::LockFreeQueue() {
    Node* dummy = new Node;
    head.store(dummy);
    tail.store(dummy);
}

template<typename T>
LockFreeQueue<T>::~LockFreeQueue() {
    while (Node* const old_head = head.load()) {
        head.store(old_head->next);
        delete old_head;
    }
}

template<typename T>
void LockFreeQueue<T>::push(T item) {
    Node* const new_node = new Node;
    T* data = new T(std::move(item));
    new_node->data.store(data);
    
    Node* prev_tail = tail.exchange(new_node);
    prev_tail->next.store(new_node);
}

template<typename T>
bool LockFreeQueue<T>::pop(T& result) {
    Node* head_node = head.load();
    Node* const new_head = head_node->next.load();
    
    if (new_head == nullptr) {
        return false; // Queue is empty
    }
    
    T* const data = new_head->data.exchange(nullptr);
    head.store(new_head);
    delete head_node;
    
    if (data) {
        result = *data;
        delete data;
        return true;
    }
    
    return false;
}

template<typename T>
bool LockFreeQueue<T>::empty() const {
    Node* head_node = head.load();
    Node* next_node = head_node->next.load();
    return next_node == nullptr;
}

template<typename T>
size_t LockFreeQueue<T>::size() const {
    size_t count = 0;
    Node* current = head.load()->next.load();
    
    while (current != nullptr) {
        count++;
        current = current->next.load();
    }
    
    return count;
}

// Explicit template instantiation
template class LockFreeQueue<Order>;
template class LockFreeQueue<MulticastMessage>;


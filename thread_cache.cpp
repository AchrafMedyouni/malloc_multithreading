#include "thread_cache.hpp"


void ThreadCache::push(size_t idx, FreeBlock* block, CentralList& list) {
    assert(idx < sizeClass::kNumClasses && "idx must be valid");
    assert(block != nullptr && "block can't be a nullptr");

    block -> next = lists_[idx];
    lists_[idx] = block;
    lens_[idx] += 1;
    FreeBlock* tail = block;
    if (lens_[idx] > kMaxLen){
        for (size_t i{0}; i < kbatch-1; ++i) {
            tail = tail -> next;
        }
        lists_[idx] = tail -> next;
        lens_[idx] -= kbatch;
        list.give_batch(block, tail, kbatch); 
    }

}

FreeBlock* ThreadCache::pop(size_t idx, CentralList& list) {
    assert(idx < sizeClass::kNumClasses && idx >= 0 && "idx must be valid");
    FreeBlock* block = nullptr;
    if (lens_[idx] == 0){
        size_t batch_len = list.take_batch(block, kbatch);
        if (batch_len == 0) {
            return nullptr;
        }
        lists_[idx] = block; 
        lens_[idx] += batch_len;
    } else {
        block = lists_[idx];
    }
    lists_[idx] = block -> next;
    lens_[idx] -= 1;
    block -> next = nullptr;
    return block; 
    
}
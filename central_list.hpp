#pragma once
#include "page_heap.hpp"
#include <math.h>

struct FreeBlock {
    FreeBlock* next;
};
constexpr size_t kbatch = 32; 
constexpr size_t pages_per_span(size_t idx) { 
    return (kbatch*sizeClass::size_of(idx) + os_memory::kPageSize -1 )  / os_memory::kPageSize;
}
class CentralList {
    public:
        void init(size_t idx, PageHeap* heap);
        size_t take_batch(FreeBlock*& out, size_t n);
        void give_batch(FreeBlock* head, FreeBlock* tail, size_t n);
    private: 
        bool refill();

        std::mutex   mtx_;
        FreeBlock*   head_  = nullptr;
        std::size_t  count_ = 0; // how many free blocks are held in the class 
        std::size_t  idx_   = 0;    // which size-class
        PageHeap*    heap_  = nullptr;

};

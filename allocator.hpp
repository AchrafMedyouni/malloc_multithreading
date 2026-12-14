#pragma once 
#include "thread_cache.hpp"


struct Header { 
    size_t size_class; 
    size_t unused; 
};


class Allocator {
    private: 
        PageHeap heap_; 
        CentralList centrals_[sizeClass::kNumClasses];
    public: 
        bool init();
        void* allocate(size_t n); 
        void deallocate(void* addr); 

};
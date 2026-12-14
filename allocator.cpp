#include "allocator.hpp"


static thread_local ThreadCache t_cache; 


bool Allocator::init(){
    void* mem = os_memory::reserve(arenaSize); 
    if (mem == nullptr){
        return false;
    }
    heap_.init(mem, arenaSize); 
    for (size_t i{0}; i<sizeClass::kNumClasses; ++i){
        centrals_[i].init(i, &heap_);
    }
    return true; 
}

void* Allocator::allocate(size_t n) { 
    size_t total_size = n + sizeof(Header);
    if (total_size > sizeClass::kMaxSmall) { 
        size_t pages = (total_size + os_memory::kPageSize -1 )/os_memory::kPageSize;
        Span* span = heap_.alloc_span(pages); 
        if (span == nullptr) return nullptr;
        void* addr = heap_.addr_of(span);
        Header* head = static_cast<Header*>(addr);
        head -> size_class = kNoClass;
        head -> unused = n;
        return static_cast<void*>(head + 1);
    } else {
        size_t idx = sizeClass::index_for(total_size); 
        FreeBlock* b = t_cache.pop(idx, centrals_[idx]);
        if (b == nullptr) return nullptr;
        Header* head = reinterpret_cast<Header*>(b);
        head -> size_class = idx; 
        head -> unused = n; 
        return static_cast<void*>(head + 1);
    }
}

void Allocator::deallocate(void* addr) { 
    if (addr == nullptr) return;
    Header* head = static_cast<Header*>(addr) - 1;
    if (head -> size_class == kNoClass){
        //direcly from the heap
        Span* span = heap_.span_of(head); 
        heap_.free_span(span);
    } else {
        size_t idx = head->size_class;
        t_cache.push(idx, reinterpret_cast<FreeBlock*>(head),centrals_[idx]);
    }
}
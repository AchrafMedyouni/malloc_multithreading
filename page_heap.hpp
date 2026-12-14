#pragma once
#include <cstdint>
#include <mutex>
#include <cassert>
#include "os_memory.hpp"
#include "size_classes.hpp"

constexpr size_t arenaSize = 32*1024*1024;
constexpr size_t kNumPages = arenaSize/os_memory::kPageSize;
constexpr size_t kNoClass = sizeClass::kNumClasses;

struct Span { 
    size_t start_page_id=0; 
    size_t num_pages=0; 
    Span* next = nullptr; 
    Span* prev = nullptr; 
    bool free = true;
    size_t size_class=0; 
};
// page is the smallest block of memory we will be using 
// span is a collection of multiple pages 
class PageHeap { 
    public:
        void init(void* base, size_t len); 
        Span* alloc_span(size_t num_pages); 
        void free_span(Span* span); 
        Span* span_of(void* ptr);
        void* addr_of(Span* span);
        bool check() const;
        size_t free_page_count() const;
    private: 
        Span spans_[kNumPages];
        char* base_ = nullptr; 
        std::uint32_t page_to_span_[kNumPages]; 
        std::mutex mtx_; 
        Span* free_list_ = nullptr;
        void list_insert(Span* s); 
        void list_remove(Span* s);
        void set_owner(size_t start, size_t n);
};


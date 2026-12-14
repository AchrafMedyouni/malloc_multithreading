#include "page_heap.hpp"
#include <cassert>


void PageHeap::list_insert(Span* s) { 
    /* 
        Inserts a Span at the start of the free_list_
    */
    s -> prev = nullptr;
    s -> next = free_list_; 
    if (free_list_ != nullptr) { 
        free_list_ -> prev = s;
    }
    free_list_ = s;
}

void PageHeap::list_remove(Span* s) {
    /* 
        removes a span from the free_list_ 
    */
    Span* prev = s->prev;
    Span* next = s-> next; 
    if (next != nullptr) { 
        next -> prev = prev;
    }
    if (prev != nullptr) {
        prev -> next = next; 
    } else { 
        free_list_ = s-> next;
    }
    s->next = nullptr;
    s->prev = nullptr;
}

void PageHeap::set_owner(size_t start, size_t n) { 
    /*
        Sets the owner of the spans from start to start + numPages to the span at start
    */
    assert(start + n <= kNumPages && "span doesn't fit in the block");
    for (size_t i{start}; i < start + n; ++i){
        page_to_span_[i] = start;
    }
}

void PageHeap::init(void* base, size_t len) {
    //arena size must be the same as the len that we initialize the page heap with 
    assert(base != nullptr && "base is not a null ptr"); 
    assert(len == arenaSize && "len must be equal to the arena size"); 

    base_ = static_cast<char*>(base);
    spans_[0] = Span{0, kNumPages, nullptr, nullptr, true, kNoClass} ;
    Span * ptr = &spans_[0];
    free_list_= nullptr;
    list_insert(ptr);
    set_owner(ptr->start_page_id, kNumPages);

}

Span* PageHeap::alloc_span(size_t num_pages) { 
    std::lock_guard<std::mutex> lock(mtx_);
    if (num_pages == 0 || num_pages > kNumPages) { 
        return nullptr;
    }
    Span* curr = free_list_; 
    while (curr != nullptr && curr->num_pages < num_pages) { 
        curr = curr -> next; 
    }
    // now we found the first span with a number of pages that we can use 
    if (curr == nullptr) { 
        return nullptr; 
    }
    // now if it is exactly the  number of pages we want we will return it and just remove it from the list 
    // otherwisw we will create a new span with what is left and replace this one in the free list with the new Span we created 
    if (curr -> num_pages == num_pages) { 
        curr->free = false; 
        curr -> size_class = kNoClass; 
        list_remove(curr);
        return curr; 
    } else {
        spans_[curr->start_page_id + num_pages] = Span{
            curr->start_page_id+num_pages,
            curr->num_pages - num_pages, 
            curr-> next, 
            curr-> prev, 
            true,
            kNoClass
         };
        Span* ptr = &spans_[curr->start_page_id + num_pages];
        set_owner(curr->start_page_id + num_pages, curr->num_pages - num_pages);
        list_remove(curr); 
        list_insert(ptr);
        curr -> free = false;
        curr -> num_pages = num_pages;
        curr-> size_class = kNoClass;
        return curr;
    }

}

void PageHeap::free_span(Span* span) { 
    std::lock_guard<std::mutex> lock(mtx_);
    assert(span != nullptr && "span is a nullptr");
    assert(!span->free && "span is already free");
    span -> free = true; 
    span -> size_class = kNoClass; 
    // we will now merge right and left to be able to find spans of the desired length
    size_t right = span-> start_page_id + span-> num_pages; 
    if (right < kNumPages && spans_[right].free) { 
        list_remove(&spans_[right]);
        span -> num_pages += spans_[right].num_pages;

    }
    // left span
    size_t left = span -> start_page_id -1; 
    if (span->start_page_id > 0 && spans_[page_to_span_[left]].free) { 
        Span* left_span = &spans_[page_to_span_[left]]; 
        left_span -> num_pages += span-> num_pages; 
        list_remove(left_span);
        span = left_span;
    }
    set_owner(span->start_page_id, span->num_pages);
    list_insert(span); 
}

Span* PageHeap::span_of(void* ptr) { 
    ptrdiff_t offset = (static_cast<char*>(ptr) - base_) / os_memory::kPageSize;
    if (static_cast<size_t>(offset) >= kNumPages) {
        return nullptr;
    }
    return &spans_[page_to_span_[static_cast<size_t>(offset)]];
}

void* PageHeap::addr_of(Span* span) { 
    char* addr = base_ + span->start_page_id*os_memory::kPageSize; 
    return addr;
}

bool PageHeap::check() const { 
    const Span* curr = &spans_[0];
    size_t i{0}; 
    int free_count{0};
    while (i < kNumPages) {
        for(size_t j{i}; j < i + curr->num_pages; ++j){
            assert(page_to_span_[j] == i && "pages not assigned correctly");
        }
        if (curr != nullptr && curr->free) {
            free_count += 1;
            if (i+curr->num_pages<kNumPages) assert( !spans_[i+curr->num_pages].free && "adjacent spans are free: merge failed");
            if (i > 0) assert(!spans_[page_to_span_[i-1]].free && "adjacent spans are free: merge failed");
        }
        i += curr -> num_pages; 
        curr = &spans_[i];
    }
    assert(i == kNumPages && "don't land on kNumPages: arena isn't tiled correctly");

    Span* free_ptr = free_list_; 
    if (free_ptr) assert(free_ptr -> prev == nullptr && "the head has a previous pointer");
    while (free_ptr != nullptr) {
        free_count -= 1;
        assert(free_ptr->free && "pointer in the free list not free");
        if (free_ptr->next) assert(free_ptr -> next -> prev == free_ptr && "linked list has dangling pointers");
        free_ptr = free_ptr -> next;
    }
    assert(free_count == 0 && "number of free spans is different between all spans and free list");
    return true;

}

size_t PageHeap::free_page_count() const {
    size_t n = 0;
    for (const Span* s = free_list_; s != nullptr; s = s->next) n += s->num_pages;
    return n;
}


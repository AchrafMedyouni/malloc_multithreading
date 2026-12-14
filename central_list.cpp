#include "central_list.hpp"

void CentralList::init(size_t idx, PageHeap* heap){
    assert(heap != nullptr && "heap can't be empty");
    assert(idx < sizeClass::kNumClasses && "idx must be valid");
    head_ = nullptr; 
    count_ = 0; 
    heap_ = heap; 
    idx_ = idx;
}


bool CentralList::refill() {
    // ask for a span from the PageHeap

    Span* new_span = heap_->alloc_span(pages_per_span(idx_));
    if (new_span == nullptr) {
        return false;
    }
    new_span -> size_class = idx_;

    // cutting the batch into free block and adding them to head
    //insert at the start of the block list
    char* base = static_cast<char*>(heap_ -> addr_of(new_span));
    size_t size = sizeClass::size_of(idx_);
    size_t n = new_span -> num_pages*os_memory::kPageSize/size;
    for (size_t i{0}; i < n; ++i){
        FreeBlock* block = reinterpret_cast<FreeBlock*>(base + i*size);
        if (i<n-1){
            block -> next = reinterpret_cast<FreeBlock*>(base + (i+1)*size);
        } else {
            block -> next = head_;
        }
    }
    head_ = reinterpret_cast<FreeBlock*>(base);
    count_ += n;


    return true;

}

size_t CentralList::take_batch(FreeBlock*& out, size_t n) { 
    std::lock_guard<std::mutex> lock(mtx_);
    while (count_ < n && refill()) {}
    if (head_ == nullptr or n == 0) {
        out = nullptr;
        return 0;
    }

    size_t k = std::min(n, count_);
    FreeBlock* curr = head_;
    for (size_t i{0}; i < k-1; ++i){
        curr = curr -> next;
    }
    out = head_;
    head_ = curr -> next; 
    curr -> next = nullptr; 
    count_ -= k;
    return k;
}

void CentralList::give_batch(FreeBlock* head, FreeBlock*tail, size_t n) { 
    std::lock_guard<std::mutex> lock(mtx_);
    tail -> next = head_; 
    head_ = head; 
    count_ += n; 

}
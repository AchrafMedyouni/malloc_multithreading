#pragma once 
#include "central_list.hpp"


class ThreadCache { 
    private: 

        FreeBlock* lists_[sizeClass::kNumClasses] = {};
        size_t lens_[sizeClass::kNumClasses] = {};

    public: 

        void push(size_t idx, FreeBlock* block, CentralList& list);
        FreeBlock* pop(size_t idx, CentralList& list); 

};

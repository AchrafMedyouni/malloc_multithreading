#pragma once
#include <stdio.h>

namespace os_memory{
    constexpr size_t kPageSize = 4096;
    void* reserve(size_t len);
    void release(void* ptr, size_t len);
}

#include <sys/mman.h>
#include "os_memory.hpp"

namespace os_memory {
void* reserve(size_t len) {
    if(len % kPageSize != 0){
        len += kPageSize - (len % kPageSize);
    }
    void* ptr =  mmap(nullptr, len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) { 
        perror("mmap failed"); 
        return nullptr;
    }
    return ptr;

}

void release(void* ptr, size_t len) {
    if(len % kPageSize != 0){
        len += kPageSize - (len % kPageSize);
    }
    if (munmap(ptr, len) == -1) {
        perror("munmap failed");
    }

}
}
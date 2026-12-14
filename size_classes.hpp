#include <stdlib.h>

namespace sizeClass {
    inline constexpr size_t kNumClasses = 7;
    inline constexpr size_t kMaxSmall = 1024;
    inline constexpr size_t kSizeClasses[kNumClasses] = {16, 32, 64, 128, 256, 512, 1024}; 
    constexpr size_t index_for(size_t bytes) {
        for(int i{0}; i < kNumClasses; ++i){
            if(bytes <= kSizeClasses[i]){
                return (size_t)i;
            }
        }
        return -1;
    }
    constexpr size_t size_of(size_t index) {
        return kSizeClasses[index];
    }
};

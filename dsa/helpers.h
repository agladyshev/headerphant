//
// Created by Alexey Gladyshev on 19/12/2026.
//

#ifndef HEADERPHANT_HELPERS_H
#define HEADERPHANT_HELPERS_H

#include <stdbool.h>

static inline bool does_sum_overflow_size(size_t a, size_t b) {
    return b != 0 && a > SIZE_MAX - b;
}

static inline bool does_product_overflow_size(size_t a, size_t b) {
    return b != 0 && a > SIZE_MAX / b;
}

static inline size_t align_right(size_t size, size_t alignment) {
    if (size > SIZE_MAX - (alignment - 1)) {
        return 0;
    }
    return (size + (alignment - 1)) & ~(alignment - 1);
}

static inline bool is_power_of_two(uintptr_t x) {
    return (x & (x - 1)) == 0;
}

#endif //HEADERPHANT_HELPERS_H
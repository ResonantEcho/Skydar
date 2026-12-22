#pragma once
#include <cstddef>
#include <cstring>

namespace skydar {
// Binary response buffer. Pass size explicitly to the decoder.
struct Body {
    char* data;
    std::size_t capacity;
    std::size_t size = 0;
    bool failed = false;

    bool append(const char* chunk, std::size_t length) {
        if (failed || size > capacity || length > capacity - size ||
            (length && (!data || !chunk))) {
            failed = true;
            return false;
        }
        if (length) std::memmove(data + size, chunk, length);
        size += length;
        return true;
    }
};
} // namespace skydar

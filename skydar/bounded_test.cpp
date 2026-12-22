#ifdef NDEBUG
#undef NDEBUG
#endif
#include "bounded.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main() {
    using skydar::Body;
    char buffer[6] = {'a', 'b', 'c', 'd', 'e', '!'};
    Body body{buffer, 5};
    assert(body.append(nullptr, 0));
    assert(body.append("12", 2));
    assert(body.append("\0XY", 3));
    assert(body.size == 5 && !body.failed);
    assert(std::memcmp(buffer, "12\0XY!", 6) == 0);
    assert(!body.append("?", 1) && body.failed);
    assert(body.size == 5 && buffer[5] == '!');
    assert(!body.append(nullptr, 0));

    Body overflow{buffer, 5};
    assert(overflow.append("A", 1));
    assert(!overflow.append("B", std::numeric_limits<std::size_t>::max()));
    assert(!overflow.append("C", 1));
    assert(overflow.failed && overflow.size == 1 && buffer[1] == '2');

    Body missing{buffer, 5};
    assert(!missing.append(nullptr, 1));
    assert(missing.failed && missing.size == 0);
    Body noStorage{nullptr, 5};
    assert(!noStorage.append("a", 1) && noStorage.failed);
    Body empty{nullptr, 0};
    assert(empty.append(nullptr, 0) && !empty.append("a", 1));
    std::puts("Skydar bounded response tests passed");
}

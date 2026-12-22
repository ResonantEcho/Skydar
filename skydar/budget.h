#pragma once
#include <cstdint>

namespace skydar {
// Unix seconds. Restore next from persistent storage before calling reserve.
// Persist a successful reservation before sending the request.
struct Budget {
    std::uint32_t next = 0;

    bool reserve(std::uint32_t now) {
        if (now < next || now > UINT32_MAX - 180u) return false;
        next = now + 180u;
        return true;
    }

    void throttle(std::uint32_t now, const char* retryAfter) {
        const char* p = retryAfter ? retryAfter : "";
        while (*p == ' ' || *p == '\t') ++p;
        const char* start = p;
        std::uint32_t delay = 0;
        while (*p >= '0' && *p <= '9') {
            const unsigned digit = *p++ - '0';
            delay = delay > (UINT32_MAX - digit) / 10u
                    ? UINT32_MAX : delay * 10u + digit;
        }
        const bool digits = p != start;
        while (*p == ' ' || *p == '\t') ++p;
        if (!digits || *p) delay = 86400u;
        if (delay < 180u) delay = 180u;
        const auto deadline = delay > UINT32_MAX - now ? UINT32_MAX : now + delay;
        if (deadline > next) next = deadline;
    }
};
} // namespace skydar

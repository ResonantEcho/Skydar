#ifdef NDEBUG
#undef NDEBUG
#endif
#include "budget.h"
#include <cassert>
#include <cstdio>

int main() {
    using skydar::Budget;
    constexpr std::uint32_t now = 1800000000u;
    Budget b{};
    assert(b.reserve(now) && b.next == now + 180);
    Budget reboot{b.next};
    assert(!reboot.reserve(now - 1));
    assert(!reboot.reserve(now + 179));
    assert(reboot.reserve(now + 180));
    b.throttle(now, "0");
    assert(b.next == now + 180);
    b.throttle(now, " \t00900\t ");
    assert(b.next == now + 900);
    b.throttle(now + 1, "20");
    assert(b.next == now + 900);
    assert(!b.reserve(now + 899));
    assert(b.reserve(now + 900));
    const char* invalid[] = {nullptr, "", " ", "-7", "+700", "5.2", "900s", "12 34"};
    for (const auto value : invalid) {
        Budget bad{};
        bad.throttle(now, value);
        assert(bad.next == now + 86400);
    }
    b.throttle(now, "99999999999999999999");
    assert(b.next == UINT32_MAX);
    b.throttle(now, nullptr);
    assert(b.next == UINT32_MAX && !b.reserve(UINT32_MAX));
    Budget wrap{};
    wrap.throttle(UINT32_MAX - 1, "900");
    assert(wrap.next == UINT32_MAX);
    Budget day{};
    int requests = 0;
    for (unsigned i = 0; i < 86400; ++i)
        requests += day.reserve(now + i);
    assert(requests == 480);
    std::puts("Skydar budget tests passed");
}

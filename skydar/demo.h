#pragma once
#include "traffic.h"

namespace skydar {
// Synthetic tracks near a fictional origin. Range changes affect only clipping
// and scale. One stale track intentionally exercises the warning indicator.
inline void simulate(Frame& f, unsigned seconds) {
    f.count = 0;
    f.demo = true;
    f.offline = false;
    struct Flight {
        const char* id;
        float heading, offsetNm, alongNm, knots, age;
        int altitude;
    };
    static constexpr Flight flights[] = {
        {"SIM101",  42,  -9,  -6, 120,  1,  4200},
        {"SIM202", 118,  13,  15, 360,  2, 23000},
        {"SIM303", 205,  20,  18, 475,  0, 36000},
        {"SIM404", 310,  25, -10, 285,  4, 14000},
        {"SIM505",  89, -26, -25, 410,  1, 29000},
        {"SIM606", 240,  32, -18, 385, 52, 33000},
        {"SIM707", 162, -36,  15, 418,  3, 31000},
        {"SIM808",  55, -52,  30, 450,  1, 38000},
        {"SIM909", 272, -61,  24, 465,  2, 34000}
    };
    for (const auto& p : flights) {
        const double a = p.heading * 0.017453292519943295;
        const double along = std::fmod(120.0 + p.alongNm + seconds*p.knots/3600.0, 240.0) - 120;
        const double lat = (along*std::cos(a) - p.offsetNm*std::sin(a))/60;
        const double lon = (along*std::sin(a) + p.offsetNm*std::cos(a))/60;
        add(f, 0, 0, lat, lon, p.heading, p.age, p.id, p.altitude);
    }
}
} // namespace skydar

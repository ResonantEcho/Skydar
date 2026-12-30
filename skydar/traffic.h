#pragma once
#include <cmath>
#include <cstddef>

namespace skydar {
struct Target {
    int x, y;
    float heading, ageSec;
    char callsign[12];
    int altitudeFt;
    float distanceNm;
    char identity[12];
    int groundSpeedMph = -1; // Negative means unavailable. Zero is a valid report.
    char typeCode[5]{};
    char registration[13]{};
    char category[3]{};
    int verticalFpm = 99999; // Unknown. Zero is valid level flight.
    bool military = false; // Positive database flag only. False includes unknown.
};

struct Frame {
    int count = 0;
    float rangeNm = 50;
    bool demo = false, offline = false;
    bool snapshot=false;
    int snapshotAge=-1;
    Target targets[32]{};
};

inline bool add(Frame& f, double centerLat, double centerLon, double lat,
                double lon, float heading, float ageSec, const char* callsign,
                int altitudeFt, const char* identity = nullptr, int groundSpeedMph = -1,
                const char* typeCode = nullptr, Target** inserted = nullptr) {
    // Optional metadata may be filled in place until the next sorted insert.
    if (inserted) *inserted = nullptr;
    if (f.count < 0 || f.count > 32 || !std::isfinite(f.rangeNm) ||
        !(f.rangeNm > 0 && std::abs(centerLat) <= 90 && std::abs(lat) <= 90 &&
          std::abs(centerLon) <= 180 && std::abs(lon) <= 180 &&
          heading >= 0 && heading <= 360 && ageSec >= 0 && ageSec <= 300))
        return false;

    // Great-circle bearing and angular distance, including dateline crossings.
    constexpr double rad = 0.017453292519943295;
    const double a = centerLat * rad, b = lat * rad, d = (lon - centerLon) * rad;
    const double east = std::cos(b) * std::sin(d);
    const double north = std::cos(a)*std::sin(b) - std::sin(a)*std::cos(b)*std::cos(d);
    const double dot = std::sin(a)*std::sin(b) + std::cos(a)*std::cos(b)*std::cos(d);
    const double span = std::sqrt(east*east + north*north);
    const float nm = static_cast<float>(3440.065 * std::atan2(span, dot));
    if (nm > f.rangeNm || (f.count == 32 && nm >= f.targets[31].distanceNm))
        return false;

    const double scale = span > 0 ? 210.0 * nm / f.rangeNm / span : 0;
    Target t{240 + int(std::lround(east * scale)), 240 - int(std::lround(north * scale)),
             heading == 360 ? 0.f : heading, ageSec, {}, altitudeFt, nm, {}, groundSpeedMph};
    if (typeCode && *typeCode) {
        size_t len=0;
        while(len<4 && ((typeCode[len]>='A' && typeCode[len]<='Z') ||
                       (typeCode[len]>='0' && typeCode[len]<='9'))) ++len;
        if(!typeCode[len]) for(size_t i=0;i<len;i++) t.typeCode[i]=typeCode[i];
    }
    if (callsign) {
        for (std::size_t i = 0; i + 1 < sizeof(t.callsign) && callsign[i]; ++i) {
            const char c = callsign[i];
            t.callsign[i] = c >= 32 && c <= 126 ? c : '?';
        }
    }
    const char* key = identity && *identity ? identity : t.callsign;
    for (size_t i=0; i+1<sizeof(t.identity) && key[i]; ++i)
        t.identity[i] = key[i];
    int pos = f.count < 32 ? f.count++ : 31;
    while (pos > 0 && nm < f.targets[pos-1].distanceNm) {
        f.targets[pos] = f.targets[pos-1];
        --pos;
    }
    f.targets[pos] = t;
    if (inserted) *inserted = &f.targets[pos];
    return true;
}

inline int pick(const Frame& f, int x, int y) {
    if (x < 0 || x >= 480 || y < 0 || y >= 480) return -1;
    int best = -1, limit = 24*24 + 1;
    for (int i = 0; i < f.count && i < 32; ++i) {
        const int dx = f.targets[i].x - x, dy = f.targets[i].y - y;
        const int d2 = dx*dx + dy*dy;
        if (d2 < limit) { best = i; limit = d2; }
    }
    return best;
}
} // namespace skydar


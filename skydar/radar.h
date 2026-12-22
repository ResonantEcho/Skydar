#pragma once
#include "traffic.h"
#include <cmath>
#include <cstdio>
#include <cstdint>

namespace skydar {
// North up. The caller clears the RGB565 canvas before each frame.
template<class Canvas>
void draw(Canvas& c, const Frame& f, int selected) {
    constexpr std::uint16_t grid = 0x1228, ink = 0xbff8, live = 0x47d5;
    constexpr std::uint16_t amber = 0xfe48, dim = 0x94b3, focus = 0x6e9f;
    constexpr int mid = 240;
    for (int radius = 70; radius <= 210; radius += 70)
        c.circle(mid, mid, radius, grid);
    c.line(mid, 61, mid, 419, grid);
    c.line(20, mid, 460, mid, grid);
    c.circle(mid, mid, 3, ink);
    c.label(240, 70, "N", ink);
    c.label(34, 240, "W", ink);
    c.label(446, 240, "E", ink);
    const int count = f.count > 32 ? 32 : (f.count < 0 ? 0 : f.count);
    const bool picked = selected >= 0 && selected < count;
    int staleCount = 0;
    // Draw selection last so its heading stays visible in clusters.
    for (int i = 0; i <= count; ++i) {
        if (i == count ? !picked : i == selected) continue;
        const int id = i == count ? selected : i;
        const auto& t = f.targets[id];
        const bool old = f.offline || !(t.ageSec >= 0 && t.ageSec <= 30);
        staleCount += old;
        const auto color = old ? dim : (id == selected ? focus : live);
        if (std::isfinite(t.heading) && t.heading >= 0 && t.heading <= 360) {
            const float a = t.heading * 0.01745329252f;
            const float dx = std::sin(a), dy = -std::cos(a);
            auto stroke = [&](int u, int v, int p, int q) {
                c.line(t.x + std::lround(u*dx - v*dy), t.y + std::lround(u*dy + v*dx),
                       t.x + std::lround(p*dx - q*dy), t.y + std::lround(p*dy + q*dx), color);
            };
            stroke(10, 0, -8, 0);
            stroke(10, 0, -4, 7);
            stroke(10, 0, -4, -7);
            stroke(-8, -3, -8, 3);
        } else {
            c.circle(t.x, t.y, 4, color);
        }
        if (old) c.line(t.x - 7, t.y + 7, t.x + 7, t.y - 7, amber);
        if (id == selected) c.circle(t.x, t.y, 14, old ? amber : focus);
    }

    char buf[48];
    const char* mode = f.offline ? (f.demo ? "DEMO OFFLINE" : "OFFLINE")
                                 : (f.demo ? "DEMO" : "SKYDAR");
    if (f.snapshot) {
        c.label(mid, 30, "ADSB.lol", ink);
        if (f.offline || f.snapshotAge<0) std::snprintf(buf,sizeof buf,"OFFLINE");
        else std::snprintf(buf,sizeof buf,"SNAPSHOT %d S",f.snapshotAge);
        c.label(mid,49,buf,amber);
        c.label(mid,91,"50 NM",ink);
    } else {
        c.label(mid, 30, mode, f.offline || f.demo ? amber : ink);
        std::snprintf(buf, sizeof buf, "%.0f NM  %d STALE", f.rangeNm, staleCount);
        c.label(mid, 49, buf, staleCount ? amber : ink);
    }
    if (picked) {
        const auto& t = f.targets[selected];
        std::snprintf(buf, sizeof buf, "%.11s  %d FT", t.callsign[0] ? t.callsign : "UNKNOWN", t.altitudeFt);
        c.label(mid, 416, buf, ink);
        const bool old = f.offline || !(t.ageSec >= 0 && t.ageSec <= 30);
        if (std::isfinite(t.ageSec) && t.ageSec >= 0)
            std::snprintf(buf, sizeof buf, "%s %.0f S", old ? "STALE" : "AGE", t.ageSec);
        else
            std::snprintf(buf, sizeof buf, "STALE  AGE ?");
        c.label(mid, 439, buf, old ? amber : focus);
    } else {
        std::snprintf(buf, sizeof buf, "%d TRACKS", count);
        c.label(mid, 435, count ? buf : "NO TRACKS", ink);
    }
}
} // namespace skydar

#ifdef NDEBUG
#undef NDEBUG
#endif
#include "traffic.h"
#include "radar.h"
#include <string>
#include <cassert>
#include <cmath>
#include <cstring>
#include <limits>
#include <cstdio>

using namespace skydar;

struct MockCanvas {
    std::string labels;
    int rings = 0, highlights = 0, lines = 0;
    static void check(int x, int y) {
        assert(x >= 0 && y >= 0 && x < 480 && y < 480);
    }
    void label(int x, int y, const char* text, std::uint16_t) {
        check(x, y);
        labels += text;
        labels += '|';
    }
    bool has(const char* s) const { return labels.find(s) != std::string::npos; }
    void line(int x, int y, int u, int v, std::uint16_t) {
        check(x, y);
        check(u, v);
        ++lines;
    }
    void circle(int x, int y, int r, std::uint16_t) {
        assert(r > 0);
        check(x-r, y-r);
        check(x+r, y+r);
        if (r >= 70) ++rings;
        if (r == 14) ++highlights;
    }
};

void testRenderer() {
    Frame f{};
    f.rangeNm = 60;
    MockCanvas c{};
    draw(c, f, 0);
    assert(c.rings == 3 && c.highlights == 0 && c.has("NO TRACKS"));
    const int gridLines = c.lines;
    f.snapshot=true; f.snapshotAge=83; c={}; draw(c,f,-1);
    assert(c.has("ADSB.lol") && c.has("SNAPSHOT 83 S"));
    f.offline=true; c={}; draw(c,f,-1); assert(c.has("OFFLINE"));
    f.snapshot=false; f.offline=false;
    f.demo = true;
    assert(add(f, 0, 0, 0, 0.99, 90, 30, "SKY1", 9000));
    c = {};
    draw(c, f, 0);
    assert(c.has("DEMO") && c.has("0 STALE") && c.has("AGE 30 S"));
    assert(c.has("SKY1") && c.has("9000 FT") && c.highlights == 1);
    assert(c.lines > gridLines);
    f.targets[0].ageSec = 31;
    c = {};
    draw(c, f, 0);
    assert(c.has("1 STALE") && c.has("STALE 31 S"));
    f.offline = true;
    f.targets[0].ageSec = 1;
    c = {};
    draw(c, f, 32);
    assert(c.has("DEMO OFFLINE") && c.has("1 STALE") && c.highlights == 0);
    assert(!c.has("SKY1"));
    f.demo = false;
    f.targets[0].heading = std::numeric_limits<float>::quiet_NaN();
    c = {};
    draw(c, f, 0);
    assert(c.has("OFFLINE") && !c.has("DEMO") && c.has("STALE 1 S"));
}

int main() {
    testRenderer();
    Frame f{};
    f.rangeNm = 60;
    assert(pick(f, 240, 240) == -1);
    assert(add(f, 0, 0, 0.5, 0, 90, 300, "SKY1", 12000));
    assert(f.count == 1);
    const Target north = f.targets[0];
    assert(north.x == 240 && std::abs(north.y - 135) <= 1);
    assert(std::abs(north.distanceNm - 30) < 0.1);
    assert(north.heading == 90 && north.ageSec == 300);
    assert(north.altitudeFt == 12000 && std::strcmp(north.callsign, "SKY1") == 0);
    assert(pick(f, 264, north.y) == 0);
    assert(pick(f, 265, north.y) == -1);
    assert(pick(f, 260, north.y + 20) == -1);
    assert(add(f, 0, 0, 0.45, 0, 0, 0, "SKY2", 0));
    const int nearest = pick(f, 240, 145);
    assert(nearest >= 0 && nearest < f.count);
    assert(std::strcmp(f.targets[nearest].callsign, "SKY2") == 0);

    const double nan = std::numeric_limits<double>::quiet_NaN();
    assert(!add(f, 0, 0, nan, 0, 0, 1, "NAN", 0));
    assert(!add(f, 90, 0, 90.1, 0, 0, 1, "LAT", 0));
    assert(!add(f, 0, 0, 0, 0, 0, 301, "OLD", 0));
    assert(!add(f, 0, 0, 2, 0, 0, 1, "FAR", 0));
    assert(f.count == 2);

    Frame dateLine{};
    dateLine.rangeNm = 60;
    assert(add(dateLine, 0, 179.75, 0, -179.75, 0, 1, "EAST", 0));
    assert(std::abs(dateLine.targets[0].x - 345) <= 1 && dateLine.targets[0].y == 240);

    Frame busy{};
    busy.rangeNm = 60;
    for (int i = 40; i >= 1; i--) {
        char id[12];
        std::snprintf(id, sizeof id, "T%d", i);
        assert(add(busy, 0, 0, 0, i * 0.02, 0, 1, id, i * 100));
        assert(busy.count <= 32);
    }
    assert(busy.count == 32);
    assert(!add(busy, 0, 0, 0, 0.95, 0, 1, "OUTER", 0));
    assert(busy.count == 32);
    bool seen[33]{};
    for (const auto& t : busy.targets) {
        const int i = t.altitudeFt / 100;
        assert(i >= 1 && i <= 32 && !seen[i]);
        seen[i] = true;
    }
    MockCanvas c{};
    draw(c, busy, 31);
    assert(c.highlights == 1 && c.has("T32"));
    std::puts("Skydar traffic and renderer tests passed");
}

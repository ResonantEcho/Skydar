// Build with c++ -std=c++17 desktop.cpp -o preview
// Run ./preview > radar.svg
#include "demo.h"
#include "radar.h"

namespace {
unsigned rgb(std::uint16_t value) {
    const unsigned r = (value >> 11) * 255 / 31;
    const unsigned g = ((value >> 5) & 63) * 255 / 63;
    const unsigned b = (value & 31) * 255 / 31;
    return (r << 16) | (g << 8) | b;
}

struct SvgCanvas {
    void line(int x, int y, int u, int v, std::uint16_t color) {
        std::printf("<path d='M%d %d L%d %d' stroke='#%06x' stroke-width='%d'/>\n",
                    x, y, u, v, rgb(color), color == 0x1228 ? 1 : 2);
    }
    void circle(int x, int y, int r, std::uint16_t color) {
        std::printf("<circle cx='%d' cy='%d' r='%d' stroke='#%06x' fill='none'/>\n",
                    x, y, r, rgb(color));
    }
    void label(int x, int y, const char* text, std::uint16_t color) {
        std::printf("<text x='%d' y='%d' fill='#%06x'>", x, y, rgb(color));
        for (; *text; ++text) {
            switch (*text) {
                case '&': std::fputs("&amp;", stdout); break;
                case '<': std::fputs("&lt;", stdout); break;
                case '>': std::fputs("&gt;", stdout); break;
                default: std::putchar(*text);
            }
        }
        std::puts("</text>");
    }
};
}

int main() {
    SvgCanvas canvas;
    skydar::Frame frame;
    skydar::simulate(frame, 0);
    std::puts("<svg xmlns='http://www.w3.org/2000/svg' width='480' height='480' viewBox='0 0 480 480'>"
              "<title>Skydar simulated traffic</title>"
              "<circle cx='240' cy='240' r='240' fill='black'/>"
              "<g font-family='monospace' font-size='15' font-weight='bold' text-anchor='middle' "
              "dominant-baseline='central' stroke-linecap='round'>");
    skydar::draw(canvas, frame, 0);
    std::puts("</g></svg>");
    return std::ferror(stdout) ? 1 : 0;
}

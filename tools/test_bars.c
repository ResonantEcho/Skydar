// gcc -std=c11 -Wall -Werror -Iprobe/main tools/test_bars.c -o /tmp/test-bars
#include <assert.h>
#include "bars.h"

int main(void) {
    static uint16_t frame[HEIGHT][WIDTH];
    init_bars();
    for (int y = 0; y < HEIGHT; y += 10)
        draw_rows(frame[y], y, 10, UINT32_MAX);
    const uint16_t expected[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0};
    for (int y = 0; y < HEIGHT; ++y)
        for (int x = 0; x < WIDTH; ++x)
            assert(frame[y][x] == ((x < 4 || x > 795 || y < 4 || y > 475)
                                     ? 0xffff : expected[x / 160]));
    for (int y = 0; y < HEIGHT; y += HEIGHT - 1) {
        for (int x = 0; x < WIDTH; x += WIDTH - 1) {
            draw_rows(frame[y], y, 1, ((unsigned)y << 16) | x);
            assert(frame[y][x] == 0xffff);
            assert(frame[y][x ? x-10 : x+10] == 0);
        }
    }
    draw_rows(frame[240], 240, 1, (240u << 16) | 400);
    assert(frame[240][400] == 0xffff && frame[240][412] == 0 && frame[240][413] == 31);
}

// Emit four 800x480 PPM images in page order using the firmware renderer.
#include "../hosyond/main/ui.cpp"

int main() {
    static uint16_t pixels[480*800];
    for (int page=0;page<skydar::Pages;page++) {
        ui.page=skydar::Page(page);
        render_frame(pixels,875);
        std::printf("P6\n800 480\n255\n");
        for (auto p:pixels) {
            std::putchar((p>>8)&248);
            std::putchar((p>>3)&252);
            std::putchar((p&31)<<3);
        }
    }
    return std::ferror(stdout) ? 1 : 0;
}

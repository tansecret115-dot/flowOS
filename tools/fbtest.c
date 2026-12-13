/* Minimal framebuffer smoke test used only during boot bring-up. */
#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

int main(void) {
    int fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) { perror("open /dev/fb0"); return 1; }
    struct fb_var_screeninfo vi;
    struct fb_fix_screeninfo fi;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vi) || ioctl(fd, FBIOGET_FSCREENINFO, &fi)) {
        perror("ioctl"); return 1;
    }
    printf("fb: %ux%u bpp=%u line=%u\n", vi.xres, vi.yres, vi.bits_per_pixel, fi.line_length);
    fflush(stdout);
    size_t len = fi.line_length * vi.yres;
    uint8_t *fb = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fb == MAP_FAILED) { perror("mmap"); return 1; }
    for (unsigned y = 0; y < vi.yres; y++) {
        uint32_t *row = (uint32_t *)(fb + y * fi.line_length);
        for (unsigned x = 0; x < vi.xres; x++) {
            uint8_t r = (uint8_t)(x * 255 / vi.xres);
            uint8_t g = (uint8_t)(y * 255 / vi.yres);
            row[x] = 0xff000000u | (r << 16) | (g << 8) | 0x55;
        }
    }
    /* Holo-blue crosshair so we can confirm coordinates/orientation. */
    for (int i = 0; i < 200; i++) {
        int cx = (int)vi.xres / 2, cy = (int)vi.yres / 2;
        if (cx + i < (int)vi.xres) ((uint32_t *)(fb + (cy + 10) * fi.line_length))[cx + i] = 0xff33b5e5u;
        if (cy + i < (int)vi.yres) ((uint32_t *)(fb + (cy + i) * fi.line_length))[cx] = 0xff33b5e5u;
    }
    sleep(2);
    printf("fbtest: painted %zux%u\n", (size_t)vi.xres, vi.yres);
    return 0;
}

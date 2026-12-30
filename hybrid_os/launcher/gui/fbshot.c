#include <fcntl.h>
#include <linux/fb.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

/* Zrzut aktualnego /dev/fb0 (32bpp) do pliku 24-bit BMP — zero zależności */
int main(int argc, char **argv) {
    if (argc < 2) return 1;
    int fd = open("/dev/fb0", O_RDONLY);
    if (fd < 0) return 2;
    struct fb_fix_screeninfo fi;
    struct fb_var_screeninfo vi;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &fi) < 0 ||
        ioctl(fd, FBIOGET_VSCREENINFO, &vi) < 0 ||
        vi.bits_per_pixel != 32) {
        close(fd);
        return 3;
    }
    void *map = mmap(NULL, fi.smem_len, PROT_READ, MAP_SHARED, fd, 0);
    if (map == MAP_FAILED) { close(fd); return 4; }

    FILE *f = fopen(argv[1], "wb");
    if (!f) { munmap(map, fi.smem_len); close(fd); return 5; }

    uint32_t w = vi.xres, h = vi.yres;
    uint32_t stride_px = fi.line_length / 4u;
    uint32_t row_bytes = w * 3u;
    uint32_t pad = (4u - (row_bytes % 4u)) % 4u;
    uint32_t stride = row_bytes + pad;
    uint32_t img_size = stride * h;
    uint32_t file_size = 54u + img_size;
    uint8_t hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    memcpy(hdr + 2, &file_size, 4);
    uint32_t off = 54, hs = 40;
    uint16_t planes = 1, bpp = 24;
    memcpy(hdr + 10, &off, 4);
    memcpy(hdr + 14, &hs, 4);
    memcpy(hdr + 18, &w, 4);
    memcpy(hdr + 22, &h, 4);
    memcpy(hdr + 26, &planes, 2);
    memcpy(hdr + 28, &bpp, 2);
    memcpy(hdr + 34, &img_size, 4);
    fwrite(hdr, 1, 54, f);

    uint8_t *row = calloc(1, stride);
    const uint32_t *px = (const uint32_t *)map;
    if (row) {
        for (int y = (int)h - 1; y >= 0; --y) {
            const uint32_t *src = px + (size_t)y * stride_px;
            for (uint32_t x = 0; x < w; ++x) {
                uint32_t p = src[x];
                row[x * 3 + 0] = (uint8_t)(p & 0xFF);
                row[x * 3 + 1] = (uint8_t)((p >> 8) & 0xFF);
                row[x * 3 + 2] = (uint8_t)((p >> 16) & 0xFF);
            }
            fwrite(row, 1, stride, f);
        }
        free(row);
    }
    fflush(f);
    fsync(fileno(f));
    fclose(f);
    munmap(map, fi.smem_len);
    close(fd);
    return 0;
}

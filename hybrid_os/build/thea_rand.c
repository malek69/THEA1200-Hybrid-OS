/* libthea_rand.so: arc4random z /dev/urandom. glibc 2.39 konczy program na jadrze bez getrandom (3.10). */
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
void arc4random_buf(void *b, size_t n) {
    static int fd = -1;
    if (fd < 0) fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
    unsigned char *p = b;
    while (n) { ssize_t r = read(fd, p, n); if (r <= 0) abort(); p += r; n -= (size_t)r; }
}
uint32_t arc4random(void) { uint32_t v; arc4random_buf(&v, sizeof v); return v; }
uint32_t arc4random_uniform(uint32_t m) {
    if (m < 2) return 0;
    uint32_t min = -m % m, v;
    do v = arc4random(); while (v < min);
    return v % m;
}

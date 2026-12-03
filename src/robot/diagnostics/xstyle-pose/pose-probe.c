#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

static unsigned long long birth(unsigned pid) {
    char p[80], b[4096];
    snprintf(p, sizeof p, "/proc/%u/stat", pid);
    FILE *f = fopen(p, "r");
    if (!f)
        return 0;
    char *v = fgets(b, sizeof b, f);
    fclose(f);
    if (!v)
        return 0;
    v = strrchr(b, ')');
    if (!v)
        return 0;
    v += 2;
    for (int i = 3; i < 22; i++) {
        v = strchr(v, ' ');
        if (!v)
            return 0;
        v++;
    }
    return strtoull(v, 0, 10);
}

static int readat(int fd, uint32_t a, void *b, size_t n) {
    return pread(fd, b, n, (off_t)a) == (ssize_t)n;
}

static void hex(const unsigned char *b, size_t n) {
    putchar('"');
    for (size_t i = 0; i < n; i++)
        printf("%02x", b[i]);
    putchar('"');
}

static uint32_t word(const unsigned char *b) {
    uint32_t v;
    memcpy(&v, b, 4);
    return v;
}

static int vector(const unsigned char *b, unsigned stride, unsigned *n) {
    uint32_t a = word(b), e = word(b + 4), c = word(b + 8);
    if (!a && !e && !c) {
        *n = 0;
        return 1;
    }
    if (a < 4096 || a > e || e > c || c - a > 409600 || (e - a) % stride || a % 4)
        return 0;
    *n = (e - a) / stride;
    return 1;
}

int main(int argc, char **argv) {
    if (argc != 4)
        return 2;
    char *end;
    unsigned long pv = strtoul(argv[1], &end, 10);
    if (*end || !pv || pv > 4194304)
        return 2;
    unsigned pid = (unsigned)pv;
    unsigned long long start = strtoull(argv[2], &end, 10);
    if (*end || !start)
        return 2;
    long seconds = strtol(argv[3], &end, 10);
    if (*end || seconds < 1 || seconds > 180)
        return 2;
    if (birth(pid) != start)
        return 3;
    char path[80];
    snprintf(path, sizeof path, "/proc/%u/exe", pid);
    struct stat exe, now;
    if (stat(path, &exe))
        return 3;
    char mem[80];
    snprintf(mem, sizeof mem, "/proc/%u/mem", pid);
    int fd = open(mem, O_RDONLY);
    if (fd < 0)
        return 4;
    uint32_t guard, vptr;
    if (!readat(fd, 0x61e774, &guard, 4) || guard != 1 || !readat(fd, 0x61e780, &vptr, 4) ||
        vptr != 0x553ee8)
        return 5;
    const uint32_t addresses[] = {0x61e774, 0x61ed24, 0x61ee98, 0x61ef84, 0x629328, 0x61bcd8};
    const size_t sizes[] = {4, 72, 24, 16, 36, 28};
    struct timespec t, delay = {0, 200000000};
    clock_gettime(CLOCK_MONOTONIC, &t);
    double deadline = t.tv_sec + t.tv_nsec / 1e9 + seconds;
    unsigned seq = 0;
    setvbuf(stdout, 0, _IOLBF, 0);
    do {
        if (birth(pid) != start || stat(path, &now) || now.st_ino != exe.st_ino ||
            now.st_dev != exe.st_dev) {
            close(fd);
            return 6;
        }
        unsigned char a[6][72] = {{0}}, b[6][72] = {{0}}, tail[64] = {0}, types[8] = {0};
        int ok = 1, stable = 1, tailok = 0;
        unsigned n = 0, nt = 0, k = 0;
        for (int i = 0; i < 6; i++)
            ok &= readat(fd, addresses[i], a[i], sizes[i]);
        if (ok && vector(a[4], 8, &n) && vector(a[4] + 12, 1, &nt) && n == nt) {
            k = n < 8 ? n : 8;
            tailok = !k || (readat(fd, word(a[4]) + 8 * (n - k), tail, k * 8) &&
                            readat(fd, word(a[4] + 12) + n - k, types, k));
        }
        for (int i = 0; i < 6; i++) {
            ok &= readat(fd, addresses[i], b[i], sizes[i]);
            stable &= !memcmp(a[i], b[i], sizes[i]);
        }
        if (ok && stable && tailok && k) {
            unsigned char t2[64], c2[8];
            tailok = readat(fd, word(a[4]) + 8 * (n - k), t2, k * 8) &&
                     readat(fd, word(a[4] + 12) + n - k, c2, k) && !memcmp(tail, t2, k * 8) &&
                     !memcmp(types, c2, k);
        }
        if (birth(pid) != start) {
            close(fd);
            return 6;
        }
        clock_gettime(CLOCK_MONOTONIC, &t);
        double ts = t.tv_sec + t.tv_nsec / 1e9;
        printf("{\"seq\":%u,\"monotonic_s\":%.6f,\"read_ok\":%s,\"stable\":%s,\"blocks\":[", seq++,
               ts, ok ? "true" : "false", stable ? "true" : "false");
        for (int i = 0; i < 6; i++) {
            if (i)
                putchar(',');
            hex(a[i], sizes[i]);
        }
        printf("],\"tail_ok\":%s,\"point_count\":%u,\"type_count\":%u,\"tail_xy\":",
               tailok ? "true" : "false", n, nt);
        hex(tail, tailok ? k * 8 : 0);
        printf(",\"tail_types\":");
        hex(types, tailok ? k : 0);
        puts("}");
        if (ferror(stdout)) {
            close(fd);
            return 7;
        }
        if (ts >= deadline)
            break;
        nanosleep(&delay, 0);
    } while (1);
    close(fd);
    return 0;
}

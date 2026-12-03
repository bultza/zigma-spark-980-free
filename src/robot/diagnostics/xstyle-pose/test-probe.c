#define main probe_main
#include "pose-probe.c"
#undef main
#include <assert.h>

int main(void) {
    unsigned n;
    uint32_t v[3] = {0, 0, 0};
    assert(vector((void *)v, 8, &n) && n == 0);
    v[0] = 4096;
    v[1] = 4160;
    v[2] = 4200;
    assert(vector((void *)v, 8, &n) && n == 8);
    v[1] = 4095;
    assert(!vector((void *)v, 8, &n));
    v[1] = 4097;
    assert(!vector((void *)v, 8, &n));
    v[1] = 4160;
    v[2] = 4096 + 409601;
    assert(!vector((void *)v, 8, &n));
    assert(birth(getpid()) > 0);
    assert(!birth(4194304));
    puts("bounds and process identity PASS");
    return 0;
}

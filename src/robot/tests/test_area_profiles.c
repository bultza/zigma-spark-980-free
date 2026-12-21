#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include "../src/zigma_area_command.h"

int main(void) {
    for (size_t i = 0; i < sizeof zigma_app_profiles / sizeof *zigma_app_profiles; i++)
        assert(multi_area_verified(zigma_app_profiles[i].sha256));
    assert(!multi_area_verified("0000000000000000000000000000000000000000000000000000000000000000"));
    puts("area app-server hash gate PASS");
    return 0;
}

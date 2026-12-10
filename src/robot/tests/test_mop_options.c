#define _GNU_SOURCE
#include <sys/types.h>
#include <unistd.h>
#include <stdint.h>
#undef _XOPEN_SOURCE
#undef _DEFAULT_SOURCE
static off_t tearing_address;
static unsigned tearing_reads;
static ssize_t test_pread(int fd, void *buf, size_t count, off_t offset);
#define pread test_pread
#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#undef pread
#include <assert.h>

static ssize_t test_pread(int fd, void *buf, size_t count, off_t offset) {
    ssize_t n = pread(fd, buf, count, offset);
    if (tearing_address && offset == tearing_address && n >= 28 && ++tearing_reads == 2)
        ((int32_t *)buf)[5] ^= 1;
    return n;
}

int main(void) {
    char path[] = "/tmp/mop-profile-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    unlink(path);
    cJSON *o = cJSON_CreateObject();
    for (size_t n = 0; n < sizeof zigma_app_profiles / sizeof *zigma_app_profiles; n++) {
        const struct zigma_app_profile *p = &zigma_app_profiles[n];
        for (int y = 0; y <= 1; y++)
            for (int d = 0; d <= 1; d++) {
                int32_t words[25] = {2, 11, 0, 75, 1, y, d, 1};
                uint32_t initialized = 1;
                unsigned char volume = 50;
                assert(pwrite(fd, words, p->status_size, p->status) == (ssize_t)p->status_size);
                assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
                assert(pwrite(fd, words, 4, p->work_state) == 4);
                assert(pwrite(fd, &volume, 1, p->volume) == 1);
                assert(cached_app_status(o, fd, p));
                assert(cJSON_IsBool(get(o, "y_mop")) && cJSON_IsTrue(get(o, "y_mop")) == y);
                assert(cJSON_IsBool(get(o, "dnd")) && cJSON_IsTrue(get(o, "dnd")) == d);
                assert(!strcmp(get(o, "accessory")->valuestring, "water_tank"));
                assert(!strcmp(get(o, "options_source")->valuestring, "app_server_cache"));
                assert(number(o, "options_read_at") > 0);
                for (int key = 5; key <= 6; key++) {
                    int32_t bad = 255;
                    assert(pwrite(fd, &bad, 4, p->status + 4 * key) == 4);
                    assert(cached_app_status(o, fd, p));
                    assert(cJSON_IsNull(get(o, key == 5 ? "y_mop" : "dnd")));
                    assert(pwrite(fd, &words[key], 4, p->status + 4 * key) == 4);
                }
                // Swapping the accessory must not reset either stored setting.
                words[1] = 0;
                words[2] = 11;
                assert(pwrite(fd, words, p->status_size, p->status) == (ssize_t)p->status_size);
                assert(cached_app_status(o, fd, p));
                assert(!strcmp(get(o, "accessory")->valuestring, "dustbin"));
                assert(cJSON_IsTrue(get(o, "y_mop")) == y && cJSON_IsTrue(get(o, "dnd")) == d);
                tearing_address = p->status;
                tearing_reads = 0;
                assert(!cached_app_status(o, fd, p));
                tearing_address = 0;
                assert(cJSON_IsNull(get(o, "y_mop")) && cJSON_IsNull(get(o, "dnd")));
                initialized = 0;
                assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
                assert(!cached_app_status(o, fd, p));
                assert(cJSON_IsNull(get(o, "y_mop")) && cJSON_IsNull(get(o, "dnd")));
                assert(number(o, "options_read_at") == 0);
            }
        assert(!cached_app_status(o, -1, p));
        assert(cJSON_IsNull(get(o, "y_mop")) && cJSON_IsNull(get(o, "dnd")));
    }
    assert(!cached_app_status(o, fd, NULL));
    assert(cJSON_IsNull(get(o, "y_mop")));
    cJSON_Delete(o);
    close(fd);
    puts("Six profile option readers: boolean combinations, invalid/unavailable state and "
         "accessory swaps PASS");
}

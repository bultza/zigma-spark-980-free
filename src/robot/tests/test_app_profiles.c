/* Synthetic fixtures at the independently reviewed native cache addresses. */
#define _GNU_SOURCE
#include <sys/types.h>
#include <unistd.h>
#include <stdint.h>
#undef _XOPEN_SOURCE
#undef _DEFAULT_SOURCE
static off_t changing_address;
static int changing_reads;
static ssize_t test_pread(int fd, void *buf, size_t count, off_t offset);
#define pread test_pread
#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#undef pread
#include <assert.h>

static ssize_t test_pread(int fd, void *buf, size_t count, off_t offset) {
    ssize_t result = pread(fd, buf, count, offset);
    if (changing_address && offset == changing_address && count == 4 && result == 4 &&
        ++changing_reads == 2) {
        int32_t changed = 4;
        memcpy(buf, &changed, 4);
    }
    return result;
}

int main(void) {
    const struct zigma_app_profile *p =
        zigma_app_profile_hash("8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c");
    assert(p && !strcmp(p->name, "zigma-issue04"));
    assert(!zigma_app_profile_hash("unknown"));
    char file[] = "/tmp/zigma-app-profile-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    int32_t state[25] = {2, 1, 11, 56, 1, 1, 0, 1, 1, 0, 0, 0};
    state[24] = 100;
    uint32_t initialized = 1;
    unsigned char volume = 100;
    assert(pwrite(fd, state, sizeof state, 0x49c44) == sizeof state);
    assert(pwrite(fd, &initialized, 4, 0x4ab5c) == 4);
    assert(pwrite(fd, &volume, 1, 0x49d92) == 1);
    cJSON *o = cJSON_CreateObject();
    assert(cached_status_profile(o, fd, p));
    assert(number(o, "battery_level") == 56);
    assert(number(o, "volume") == 100);
    assert(!cached_status_profile(o, fd, &zigma_app_profiles[0]));
    assert(!cached_status_profile(o, fd, NULL));
    initialized = 0;
    assert(pwrite(fd, &initialized, 4, 0x4ab5c) == 4);
    assert(!cached_status_profile(o, fd, p));
    initialized = 1;
    assert(pwrite(fd, &initialized, 4, 0x4ab5c) == 4);
    state[3] = 101;
    assert(pwrite(fd, state, sizeof state, 0x49c44) == sizeof state);
    assert(!cached_status_profile(o, fd, p));

    /* The UART build preserves the 100-byte contract at different addresses.
     * An initialized Issue04 cache alone must never validate this profile. */
    const struct zigma_app_profile *uart =
        zigma_app_profile_hash("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc");
    assert(uart && !strcmp(uart->name, "zigma-uart-20261212"));
    assert(uart->status == 0x4998c && uart->initialized == 0x4a8a4 && uart->volume == 0x49ada &&
           uart->zones == 0x4a8d0 && uart->status_size == 100 && uart->work_state == 0x49a14);
    assert(!cached_status_profile(o, fd, uart));

    /* Caccamora cache stays at70 while the independently reported MCU state is11. */
    p = &zigma_app_profiles[0];
    state[0] = 70;
    state[1] = 0;
    state[3] = 97;
    state[24] = 50;
    assert(pwrite(fd, state, sizeof state, p->status) == sizeof state);
    assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
    int32_t work = 11;
    assert(pwrite(fd, &work, 4, 0x48eac) == 4);
    assert(cached_status_profile(o, fd, p));
    cached_work_state(o, fd, p);
    assert(!strcmp(get(o, "working_status")->valuestring, "AutoClean"));
    assert(number(o, "vendor_state_code") == 70 && number(o, "working_state_code") == 11);
    assert(number(o, "observed_at") == 0);
    assert(number(get(o, "fan"), "level") == 2 && number(get(o, "fan"), "percent") == 50);
    work = 4;
    assert(pwrite(fd, &work, 4, 0x48eac) == 4);
    cached_work_state(o, fd, p);
    assert(!strcmp(get(o, "working_status")->valuestring, "Hibernating"));
    work = 999;
    assert(pwrite(fd, &work, 4, 0x48eac) == 4);
    cached_work_state(o, fd, p);
    assert(!strcmp(get(o, "working_status")->valuestring, "unknown"));
    replace_value(o, "working_status", cJSON_CreateString("Standby"));
    cached_work_state(o, fd, NULL);
    assert(!strcmp(get(o, "working_status")->valuestring, "Standby"));
    status_fan(o, 99, 101);
    assert(cJSON_IsNull(get(get(o, "fan"), "level")));
    assert(cJSON_IsNull(get(get(o, "fan"), "percent")));
    /* All catalogue profiles normalize the same native state codes, despite
     * different cache sizes and Puron's separate decoder. No hardware implied. */
    const int codes[] = {4, 70, 11};
    const char *names[] = {"Hibernating", "CleanDone", "AutoClean"};
    for (size_t i = 0; i < sizeof zigma_app_profiles / sizeof *zigma_app_profiles; i++) {
        p = &zigma_app_profiles[i];
        for (size_t j = 0; j < sizeof codes / sizeof *codes; j++) {
            int32_t sample[25] = {0};
            sample[0] = codes[j];
            sample[3] = 75;
            assert(pwrite(fd, sample, p->status_size, p->status) == (ssize_t)p->status_size);
            assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
            assert(pwrite(fd, &volume, 1, p->volume) == 1);
            assert(pwrite(fd, &codes[j], 4, p->work_state) == 4);
            bool decoded = cached_app_status(o, fd, p);
            assert(decoded && !strcmp(get(o, "working_status")->valuestring, names[j]));
            assert(number(o, "working_state_code") == codes[j]);
            assert(!strcmp(get(o, "working_status_source")->valuestring,
                           p->work_state == p->status ? "app_server_cache"
                                                      : "robot_work_state_cache"));
            replace_value(o, "observed_at", cJSON_CreateNumber(123));
            cached_work_state(o, fd, p);
            assert(number(o, "observed_at") == 123); /* Reading cache must not renew time. */
            assert(!strcmp(get(o, "working_status")->valuestring, names[j]));
        }
        if (p->work_state != p->status) {
            /* Synthetic conflicting snapshots: use the reviewed work-state source. */
            int32_t sample[25] = {0};
            sample[0] = 70;
            sample[3] = 75;
            assert(pwrite(fd, sample, p->status_size, p->status) == (ssize_t)p->status_size);
            const int current[] = {11, 4, 2};
            const char *normalized[] = {"AutoClean", "Hibernating", "Standby"};
            for (size_t j = 0; j < 3; j++) {
                assert(pwrite(fd, &current[j], 4, p->work_state) == 4);
                assert(cached_app_status(o, fd, p));
                assert(!strcmp(get(o, "working_status")->valuestring, normalized[j]));
                assert(number(o, "vendor_state_code") == 70 &&
                       number(o, "working_state_code") == current[j]);
                assert(number(o, "observed_at") == 0);
                cJSON *health = cJSON_Parse("{\"pid\":123,\"start_ticks\":456}");
                cJSON *report = cJSON_Parse(
                    "{\"receiver_pid\":123,\"receiver_start_ticks\":456,\"received_at\":100,"
                    "\"received_monotonic_ms\":1000,\"working_status\":\"CleanDone\"}");
                assert(!core_merge_status(o, report, health));
                assert(!strcmp(get(o, "working_status")->valuestring, normalized[j]));
                cJSON_Delete(report);
                cJSON_Delete(health);
            }
        }
        /* Failed reads never leave a previous valid normalized state/code behind. */
        int32_t bad = 999;
        assert(pwrite(fd, &bad, 4, p->work_state) == 4);
        cached_work_state(o, fd, p);
        assert(!strcmp(get(o, "working_status")->valuestring, "unknown"));
        assert(cJSON_IsNull(get(o, "working_state_code")) && number(o, "observed_at") == 0);
        bad = 11;
        assert(pwrite(fd, &bad, 4, p->work_state) == 4);
        initialized = 0;
        assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
        assert(!cached_app_status(o, fd, p));
        assert(!strcmp(get(o, "working_status")->valuestring, "unknown"));
        assert(!strcmp(get(o, "working_status_source")->valuestring, "unavailable"));
        initialized = 1;
        assert(pwrite(fd, &initialized, 4, p->initialized) == 4);
        cached_work_state(o, fd, p);
        assert(!strcmp(get(o, "working_status")->valuestring, "AutoClean"));
        changing_address = p->work_state;
        changing_reads = 0;
        cached_work_state(o, fd, p);
        changing_address = 0;
        assert(!strcmp(get(o, "working_status")->valuestring, "unknown"));
        assert(cJSON_IsNull(get(o, "working_state_code")) && number(o, "observed_at") == 0);
        cached_work_state(o, -1, p);
        assert(!strcmp(get(o, "working_status")->valuestring, "unknown"));
        assert(cJSON_IsNull(get(o, "working_state_code")) && number(o, "observed_at") == 0);
        assert(!cached_app_status(o, -1, p));
        assert(!strcmp(get(o, "working_status_source")->valuestring, "unavailable"));
    }
    cJSON_Delete(o);
    close(fd);
    puts("app profiles: cache layouts and normalized 4/70/11 states PASS");
    return 0;
}

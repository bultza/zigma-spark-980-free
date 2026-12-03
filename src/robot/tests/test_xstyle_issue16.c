/* X-Style recv_packet/get_system_info layout, checked against ARM disassembly.
 * Sparse offline fixtures; no process-memory writes or drive commands. */
#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#include <assert.h>

int main(void) {
    const struct zigma_app_profile *p =
        zigma_app_profile_hash("c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6");
    assert(p && p->status_size == 92 && p->zones == 0);
    char file[] = "/tmp/okami-state-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    /* Distinct counters and flags detect accidental reuse of the 88-byte offsets. */
    int32_t a[23] = {1, 1, 11, 93, 1, 1, 0, 0, 1, 123, 45, 7, 0};
    uint32_t init = 1;
    unsigned char volume = 10;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(pwrite(fd, &init, 4, p->initialized) == 4);
    assert(pwrite(fd, &volume, 1, p->volume) == 1);
    cJSON *s = cJSON_CreateObject();
    assert(cached_status_profile(s, fd, p));
    assert(!strcmp(get(s, "working_status")->valuestring, "Standby"));
    assert(number(s, "battery_level") == 93);
    assert(number(s, "vendor_clean_area_raw") == 123 && number(s, "vendor_clean_time_raw") == 45 &&
           number(s, "vendor_error_code") == 7);
    assert(cJSON_IsTrue(get(s, "continue_clean")) && cJSON_IsFalse(get(s, "over_ridge")));
    assert(number(s, "volume") == 10);
    assert(number(s, "clean_area_m2") == 123 && number(s, "clean_time_s") == 2700);
    assert(
        !strcmp(get(s, "statistics_units_source")->valuestring, "xstyle_native_history_contract"));
    assert(number(s, "observed_at") == 0);
    assert(number(get(s, "fan"), "level") == 3 && cJSON_IsNull(get(get(s, "fan"), "percent")));
    assert(!cached_status_profile(s, fd, &zigma_app_profiles[3]));
    assert(!cached_zones_at(s, fd, 0));
    /* Preserve raw values and measurement freshness independently of units. */
    for (int i = 0; i < 2; i++) {
        a[9] = a[10] = i ? 65535 : 0;
        assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
        assert(cached_status_profile(s, fd, p));
        assert(number(s, "clean_area_m2") == a[9] && number(s, "clean_time_s") == a[10] * 60 &&
               number(s, "vendor_clean_time_raw") == a[10]);
        assert(number(s, "observed_at") == 0);
    }
    a[10] = 65536;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(!cached_status_profile(s, fd, p));
    a[9] = 123;
    a[10] = 45;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    init = 0;
    assert(pwrite(fd, &init, 4, p->initialized) == 4);
    assert(!cached_status_profile(s, fd, p));
    init = 1;
    assert(pwrite(fd, &init, 4, p->initialized) == 4);
    a[3] = 101;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(!cached_status_profile(s, fd, p));
    a[3] = 93;
    a[0] = 999;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(!cached_status_profile(s, fd, p));
    assert(ftruncate(fd, p->status + 40) == 0);
    assert(!cached_status_profile(s, fd, p));
    cJSON_Delete(s);
    close(fd);
    char refpath[] = "/tmp/xstyle-reference-XXXXXX";
    fd = mkstemp(refpath);
    assert(fd >= 0);
    unlink(refpath);
    const struct navigation_profile *nav =
        navigation_profile_hash("dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade");
    unsigned char guard = 1;
    uint32_t id = 20;
    assert(pwrite(fd, &guard, 1, 0x6299e8) == 1);
    assert(pwrite(fd, &id, 4, 0x629a30) == 4);
    cJSON *ref = xstyle_map_reference(fd, nav);
    assert(ref && !strcmp(get(ref, "id")->valuestring, "20"));
    assert(cJSON_IsFalse(get(ref, "live")) && cJSON_IsFalse(get(ref, "pose_available")) &&
           cJSON_IsFalse(get(ref, "saved_map_aligned")));
    assert(cJSON_IsNull(get(ref, "pose")) && cJSON_IsNull(get(ref, "map_valid")) &&
           cJSON_IsNull(get(ref, "saved_file_id")));
    cJSON_Delete(ref);
    assert(!xstyle_map_reference(fd, &navigation_profiles[0]));
    guard = 0;
    assert(pwrite(fd, &guard, 1, 0x6299e8) == 1);
    assert(!xstyle_map_reference(fd, nav));
    guard = 1;
    assert(pwrite(fd, &guard, 1, 0x6299e8) == 1);
    for (unsigned i = 0; i < 2; i++) {
        id = i ? UINT32_MAX : 0;
        assert(pwrite(fd, &id, 4, 0x629a30) == 4);
        assert(!xstyle_map_reference(fd, nav));
    }
    assert(ftruncate(fd, 0x629a32) == 0);
    assert(!xstyle_map_reference(fd, nav));
    close(fd);
    puts("X-Style cache and map reference tests passed");
    return 0;
}

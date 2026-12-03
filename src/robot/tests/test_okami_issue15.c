/* Issue15 recv_packet/get_system_info layout, checked against ARM disassembly.
 * Synthetic host/ARM fixture; no robot access or drive commands. */
#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#include <assert.h>

int main(void) {
    const struct zigma_app_profile *p =
        zigma_app_profile_hash("2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034");
    assert(p && p->status_size == 88 && p->zones == 0);
    char file[] = "/tmp/okami-state-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    /* Distinct counters and flags detect accidental reuse of the 92-byte offsets. */
    int32_t a[22] = {1, 1, 11, 93, 1, 0, 0, 1, 123, 45, 7, 0};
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
    assert(number(s, "observed_at") == 0);
    assert(
        !strcmp(get(s, "statistics_units_source")->valuestring, "issue15_native_history_contract"));
    assert(number(get(s, "fan"), "level") == 3 && cJSON_IsNull(get(get(s, "fan"), "percent")));
    assert(!cached_status_profile(s, fd, &zigma_app_profiles[3]));
    assert(!cached_zones_at(s, fd, 0));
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
    /* Raw IPC agreement preserves the proven normalization. */
    replace_value(s, "app_server_profile", cJSON_CreateString("okami-issue15"));
    cJSON *health = cJSON_Parse("{\"pid\":123,\"start_ticks\":456}");
    cJSON *report = cJSON_Parse(
        "{\"receiver_pid\":123,\"receiver_start_ticks\":456,\"received_at\":100,\"received_"
        "monotonic_ms\":1000,\"working_status\":\"Standby\",\"battery_level\":93,\"error\":"
        "\"VendorError7\",\"vendor_clean_area_raw\":123,\"vendor_clean_time_raw\":45,\"clean_area_"
        "m2\":123,\"clean_time_s\":2700,\"complete_status_report\":true}");
    assert(core_merge_status(s, report, health));
    assert(cJSON_IsTrue(get(s, "core_report_matches_cache")) &&
           cJSON_IsTrue(get(s, "complete_status_report")));
    assert(number(s, "clean_area_m2") == 123 && number(s, "clean_time_s") == 2700);
    replace_value(s, "telemetry_source", cJSON_CreateString("app_server_cache"));
    replace_value(report, "vendor_clean_time_raw", cJSON_CreateNumber(44));
    assert(!core_merge_status(s, report, health));
    replace_value(report, "vendor_clean_time_raw", cJSON_CreateNumber(45));
    replace_value(report, "receiver_start_ticks", cJSON_CreateNumber(457));
    assert(!core_merge_status(s, report, health));
    cJSON_Delete(health);
    cJSON_Delete(report);
    a[0] = 1;
    a[8] = 65535;
    a[9] = 65535;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(cached_status_profile(s, fd, p));
    assert(number(s, "clean_time_s") == 3932100 && number(s, "clean_area_m2") == 65535);
    a[8] = 0;
    a[9] = 0;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(cached_status_profile(s, fd, p));
    assert(cJSON_IsNumber(get(s, "clean_time_s")) && number(s, "clean_time_s") == 0 &&
           number(s, "clean_area_m2") == 0);
    a[9] = 65536;
    assert(pwrite(fd, a, sizeof a, p->status) == sizeof a);
    assert(!cached_status_profile(s, fd, p));
    /* Independent config initialization and signed native polygon coordinates. */
    assert(!ftruncate(fd, 0));
    uint32_t ptrs[] = {0x50000, 0x51000}, one = 1;
    unsigned char wall[20] = {0}, quad[36] = {0};
    float line[] = {1, 2, 3, 4}, corners[] = {-4, 6, -4, 9, 8, 9, 8, 6};
    memcpy(wall, &one, 4);
    memcpy(wall + 4, line, 16);
    memcpy(quad, &one, 4);
    memcpy(quad + 4, corners, 32);
    assert(pwrite(fd, &one, 4, 0x3cbd8) == 4 && pwrite(fd, ptrs, 8, 0x3cbe4) == 8);
    assert(pwrite(fd, wall, 20, ptrs[0]) == 20 && pwrite(fd, quad, 36, ptrs[1]) == 36);
    cJSON *map = cJSON_Parse("{\"map_origin\":[10,20],\"zones\":[]}");
    assert(cached_issue15_zones(map, fd));
    cJSON *zones = get(map, "zones");
    assert(cJSON_GetArraySize(zones) == 2);
    cJSON *z = cJSON_GetArrayItem(zones, 1), *pt = cJSON_GetArrayItem(get(z, "points"), 0);
    assert(number(pt, "x") == 6 && number(pt, "y") == 14 && cJSON_IsFalse(get(z, "can_clean")));
    assert(cJSON_IsFalse(get(cJSON_GetArrayItem(zones, 0), "read_only")));
    replace_value(map, "source", cJSON_CreateString("issue15_navigation_cache"));
    replace_value(map, "resolution_m", cJSON_CreateNumber(0.1));
    assert(cached_issue15_zones(map, fd));
    z = cJSON_GetArrayItem(get(map, "zones"), 1);
    pt = cJSON_GetArrayItem(get(z, "points"), 0);
    assert(number(pt, "x") == 8 && number(pt, "y") == 17);
    one = 0;
    assert(pwrite(fd, &one, 4, 0x3cbd8) == 4);
    assert(!cached_issue15_zones(map, fd));
    cJSON_Delete(map);
    cJSON_Delete(s);
    close(fd);
    char spatial[] = "/tmp/okami-spatial-XXXXXX";
    fd = mkstemp(spatial);
    assert(fd >= 0);
    unlink(spatial);
    assert(!navigation_profile_hash(
        "7c9cbd01f1f115252ac5af002e7e17c8fcff745a3d43fe20a7dbc124f6672bc7")); /* Damaged build is
                                                                                 not the supported
                                                                                 profile. */
    const struct navigation_profile *nav =
        navigation_profile_hash("74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6");
    unsigned char g = 1, block[28] = {0}, relo = 1;
    uint32_t id = 1234;
    float xy[3] = {1.25f, -2.5f, 3.0f}, correction = 1.0f;
    block[1] = block[2] = 1;
    memcpy(block + 4, xy, 12);
    memcpy(block + 24, &correction, 4);
    assert(pwrite(fd, &g, 1, 0x718ad8) == 1);
    assert(pwrite(fd, block, 28, 0x718ae0 + 0xcc) == 28);
    assert(pwrite(fd, &id, 4, 0x718ae0 + 0x294) == 4);
    assert(pwrite(fd, &relo, 1, 0x718ae0 + 0x330) == 1);
    cJSON *ref = issue15_spatial_cache(fd, nav);
    assert(ref);
    assert(!strcmp(get(ref, "id")->valuestring, "1234"));
    assert(cJSON_IsNull(get(ref, "saved_file_id")) &&
           cJSON_IsFalse(get(ref, "saved_map_aligned")) && cJSON_IsFalse(get(ref, "live")));
    assert(cJSON_IsTrue(get(ref, "pose_available")));
    cJSON *pose = get(ref, "pose");
    assert(get(pose, "x")->valuedouble == 1.25 && get(pose, "y")->valuedouble == -2.5 &&
           fabs(get(pose, "heading")->valuedouble - atan2(sin(4.), cos(4.))) < 1e-6);
    cJSON_Delete(ref);
    assert(!issue15_spatial_cache(fd, &navigation_profiles[0]));
    block[2] = 0;
    assert(pwrite(fd, block, 28, 0x718ae0 + 0xcc) == 28);
    ref = issue15_spatial_cache(fd, nav);
    assert(ref && cJSON_IsFalse(get(ref, "pose_available")) && cJSON_IsNull(get(ref, "pose")));
    cJSON_Delete(ref);
    block[2] = 1;
    float bad = NAN;
    memcpy(block + 4, &bad, 4);
    assert(pwrite(fd, block, 28, 0x718ae0 + 0xcc) == 28);
    ref = issue15_spatial_cache(fd, nav);
    assert(ref && !cJSON_IsTrue(get(ref, "pose_available")));
    cJSON_Delete(ref);
    memcpy(block + 4, xy, 12);
    assert(pwrite(fd, block, 28, 0x718ae0 + 0xcc) == 28);
    id = 0;
    assert(pwrite(fd, &id, 4, 0x718ae0 + 0x294) == 4);
    ref = issue15_spatial_cache(fd, nav);
    assert(ref && !strcmp(get(ref, "id")->valuestring, "0") &&
           !cJSON_IsTrue(get(ref, "pose_available")));
    cJSON_Delete(ref);
    id = UINT32_MAX;
    assert(pwrite(fd, &id, 4, 0x718ae0 + 0x294) == 4);
    assert(!issue15_spatial_cache(fd, nav));
    id = 1234;
    assert(pwrite(fd, &id, 4, 0x718ae0 + 0x294) == 4);
    relo = 2;
    assert(pwrite(fd, &relo, 1, 0x718ae0 + 0x330) == 1);
    assert(!issue15_spatial_cache(fd, nav));
    relo = 1;
    assert(pwrite(fd, &relo, 1, 0x718ae0 + 0x330) == 1);
    g = 0;
    assert(pwrite(fd, &g, 1, 0x718ad8) == 1);
    assert(!issue15_spatial_cache(fd, nav));
    g = 1;
    assert(pwrite(fd, &g, 1, 0x718ad8) == 1);
    assert(ftruncate(fd, 0x718ae0 + 0x295) == 0);
    assert(!issue15_spatial_cache(fd, nav));
    close(fd);
    puts("OKAMI issue15 telemetry and spatial reference: PASS");
    return 0;
}

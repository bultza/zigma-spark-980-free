#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#include <assert.h>

static void put32(unsigned char *b, int off, uint32_t v) {
    memcpy(b + off, &v, 4);
}

static void putf(unsigned char *b, int off, float v) {
    memcpy(b + off, &v, 4);
}

static void write_at(int fd, uint32_t address, const void *p, size_t n) {
    assert(pwrite(fd, p, n, address) == (ssize_t)n);
}

int main(void) {
    char file[] = "/tmp/issue15-active-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    const struct navigation_profile *p =
        navigation_profile_hash("74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6");
    unsigned char debug_guard = 1;
    uint32_t mark = 100;
    write_at(fd, 0x77dfc0, &debug_guard, 1);
    write_at(fd, 0x77df88, &mark, 4);
    cJSON *progress = issue15_pose_progress(fd, p, 123, 1000);
    assert(progress && !cJSON_IsTrue(get(progress, "advance_observed")) &&
           !cJSON_IsTrue(get(progress, "progress_recent")));
    cJSON_Delete(progress);
    mark = 101;
    write_at(fd, 0x77df88, &mark, 4);
    progress = issue15_pose_progress(fd, p, 123, 2000);
    assert(cJSON_IsTrue(get(progress, "progress_recent")) &&
           get(progress, "advance_window_start_monotonic_ms")->valuedouble == 1000);
    assert(cJSON_IsFalse(get(progress, "pose_measurement_time_known")));
    cJSON_Delete(progress);
    progress = issue15_pose_progress(fd, p, 123, 17001);
    assert(progress && !cJSON_IsTrue(get(progress, "progress_recent")));
    cJSON_Delete(progress);
    mark = 102;
    write_at(fd, 0x77df88, &mark, 4);
    progress = issue15_pose_progress(fd, p, 123, 40000);
    assert(progress && !cJSON_IsTrue(get(progress, "progress_recent")));
    cJSON_Delete(progress); /* Long sample gap is not recent evidence. */
    mark = 103;
    write_at(fd, 0x77df88, &mark, 4);
    progress = issue15_pose_progress(fd, p, 123, 41000);
    assert(cJSON_IsTrue(get(progress, "progress_recent")));
    cJSON_Delete(progress);
    progress = issue15_pose_progress(fd, p, 124, 42000);
    assert(progress && !cJSON_IsTrue(get(progress, "advance_observed")));
    cJSON_Delete(progress);
    mark = 1;
    write_at(fd, 0x77df88, &mark, 4);
    progress = issue15_pose_progress(fd, p, 124, 43000);
    assert(progress && !cJSON_IsTrue(get(progress, "advance_observed")));
    cJSON_Delete(progress);
    debug_guard = 0;
    write_at(fd, 0x77dfc0, &debug_guard, 1);
    assert(!issue15_pose_progress(fd, p, 124, 44000));
    debug_guard = 1;
    write_at(fd, 0x77dfc0, &debug_guard, 1);
    assert(!issue15_pose_progress(fd, &navigation_profiles[0], 124, 45000));
    progress = issue15_pose_progress(fd, p, 124, 46000);
    assert(progress && !cJSON_IsTrue(get(progress, "advance_observed")));
    cJSON_Delete(progress);
    unsigned char meta[68] = {0}, t[36] = {0}, grid[48], guard = 1, types[] = {0, 2};
    float path[] = {0.5f, -0.5f, 1.0f, 0.0f};
    for (int i = 0; i < 48; i++)
        grid[i] = i % 6 == 0   ? 119
                  : i % 6 == 1 ? 120
                  : i % 6 == 2 ? 129
                  : i % 6 == 3 ? 130
                  : i % 6 == 4 ? 0
                               : 255;
    put32(meta, 24, 0x800000);
    put32(meta, 28, 0x800030);
    put32(meta, 32, 0x800030);
    put32(meta, 52, 8);
    put32(meta, 56, 6);
    putf(meta, 44, 4.8f);
    putf(meta, 48, 2.2f);
    putf(meta, 60, 0.5f);
    putf(meta, 36, 1);
    putf(meta, 40, 2);
    put32(t, 0, 0x801000);
    put32(t, 4, 0x801010);
    put32(t, 8, 0x801010);
    put32(t, 12, 0x802000);
    put32(t, 16, 0x802002);
    put32(t, 20, 0x802002);
    putf(t, 24, 0.5);
    putf(t, 28, -1);
    putf(t, 32, 0);
    write_at(fd, 0x718f90, &guard, 1);
    write_at(fd, 0x718fa0 + 0x5a4, meta, 68);
    write_at(fd, 0x71880c, t, 36);
    write_at(fd, 0x800000, grid, 48);
    write_at(fd, 0x801000, path, sizeof path);
    write_at(fd, 0x802000, types, 2);
    cJSON *m = issue15_active_cache(fd, p, 123);
    assert(m);
    assert(cJSON_IsFalse(get(m, "live")) && cJSON_IsNull(get(m, "measured_at")) &&
           cJSON_IsNull(get(m, "saved_file_id")));
    int expected[] = {1, 3, 3, 0, 1, 0};
    for (int i = 0; i < 48; i++)
        assert(cJSON_GetArrayItem(get(m, "cells"), i)->valueint == expected[i % 6]);
    assert(cJSON_GetArrayItem(get(m, "map_origin"), 0)->valueint == 4 &&
           cJSON_GetArrayItem(get(m, "map_origin"), 1)->valueint == 3);
    cJSON *a = cJSON_GetArrayItem(get(m, "path"), 0), *b = cJSON_GetArrayItem(get(m, "path"), 1),
          *pose = get(m, "navigation_pose");
    assert(number(a, "x") == 5 && number(a, "y") == 2 && number(b, "x") == 4 &&
           number(b, "y") == 1 && number(b, "native_type") == 2);
    assert(number(pose, "x") == 6 && number(pose, "y") == 2 &&
           fabs(get(pose, "heading")->valuedouble + acos(-1) / 2) < 1e-6);
    assert(cJSON_IsFalse(get(pose, "live")));
    cJSON_Delete(m);
    assert(!issue15_active_cache(fd, &navigation_profiles[0], 123));
    guard = 0;
    write_at(fd, 0x718f90, &guard, 1);
    assert(!issue15_active_cache(fd, p, 123));
    guard = 1;
    write_at(fd, 0x718f90, &guard, 1);
    path[0] = NAN;
    write_at(fd, 0x801000, path, sizeof path);
    m = issue15_active_cache(fd, p, 123);
    assert(m && !get(m, "navigation_pose") && !cJSON_GetArraySize(get(m, "path")));
    cJSON_Delete(m);
    path[0] = 0.5;
    write_at(fd, 0x801000, path, sizeof path);
    putf(t, 32, NAN);
    write_at(fd, 0x71880c, t, 36);
    m = issue15_active_cache(fd, p, 123);
    assert(m && !get(m, "navigation_pose") && cJSON_GetArraySize(get(m, "path")) == 2);
    cJSON_Delete(m);
    put32(t, 4, 0x800fff);
    write_at(fd, 0x71880c, t, 36);
    m = issue15_active_cache(fd, p, 123);
    assert(m && !get(m, "navigation_pose") && !cJSON_GetArraySize(get(m, "path")));
    cJSON_Delete(m);
    putf(meta, 60, 0);
    write_at(fd, 0x718fa0 + 0x5a4, meta, 68);
    assert(!issue15_active_cache(fd, p, 123));
    putf(meta, 60, 0.5);
    put32(meta, 52, UINT32_MAX);
    write_at(fd, 0x718fa0 + 0x5a4, meta, 68);
    assert(!issue15_active_cache(fd, p, 123));
    put32(meta, 52, 8);
    put32(meta, 28, 0x80002f);
    write_at(fd, 0x718fa0 + 0x5a4, meta, 68);
    assert(!issue15_active_cache(fd, p, 123));
    put32(meta, 28, 0x800030);
    write_at(fd, 0x718fa0 + 0x5a4, meta, 68);
    assert(!ftruncate(fd, 0x80002f));
    assert(!issue15_active_cache(fd, p, 123));
    close(fd);
    puts("Issue15 active raster, trajectory and published pose: PASS");
    return 0;
}

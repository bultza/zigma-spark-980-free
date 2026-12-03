/* Sparse native-memory fixtures only. No QEMU or robot process access. */
#define main observe_program_main
#include "../src/zigma_observe.c"
#undef main
#include <assert.h>

static void put32(unsigned char *p, int off, uint32_t v) {
    memcpy(p + off, &v, 4);
}

static void putf(unsigned char *p, int off, float v) {
    memcpy(p + off, &v, 4);
}

static void at(int fd, off_t off, const void *p, size_t n) {
    assert(pwrite(fd, p, n, off) == (ssize_t)n);
}

int main(void) {
    char file[] = "/tmp/xstyle-active-XXXXXX";
    int fd = mkstemp(file);
    assert(fd >= 0);
    unlink(file);
    const struct navigation_profile *p =
        navigation_profile_hash("dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade");
    unsigned char meta[68] = {0}, t[36] = {0}, grid[48], guard = 1, types[] = {1, 2};
    float path[] = {0.05f, -0.05f, 0.1f, 0};
    for (int i = 0; i < 48; i++)
        grid[i] = (unsigned char[]){0, 119, 120, 129, 130, 255}[i % 6];
    put32(meta, 24, 0x800000);
    put32(meta, 28, 0x800030);
    put32(meta, 32, 0x800030);
    put32(meta, 52, 8);
    put32(meta, 56, 6);
    putf(meta, 44, 4.8f);
    putf(meta, 48, 2.2f);
    putf(meta, 60, 0.05f);
    put32(t, 0, 0x801000);
    put32(t, 4, 0x801010);
    put32(t, 8, 0x801010);
    put32(t, 12, 0x802000);
    put32(t, 16, 0x802002);
    put32(t, 20, 0x802002);
    putf(t, 24, 0.05);
    putf(t, 28, -0.05);
    putf(t, 32, 1);
    at(fd, 0x61e774, &guard, 1);
    at(fd, 0x61ed24, meta, 68);
    at(fd, 0x629328, t, 36);
    at(fd, 0x800000, grid, 48);
    at(fd, 0x801000, path, sizeof path);
    at(fd, 0x802000, types, 2);
    cJSON *m = xstyle_active_cache(fd, p, 123);
    assert(m && cJSON_IsTrue(get(m, "available")));
    assert(!strcmp(get(m, "source")->valuestring, "xstyle_navigation_cache"));
    assert(cJSON_IsFalse(get(m, "live")) && cJSON_IsNull(get(m, "measured_at")) &&
           !get(m, "navigation_pose") && cJSON_IsFalse(get(m, "position_available")));
    int expected[] = {1, 1, 3, 3, 0, 0};
    for (int i = 0; i < 48; i++)
        assert(cJSON_GetArrayItem(get(m, "cells"), i)->valueint == expected[i % 6]);
    assert(fabs(cJSON_GetArrayItem(get(m, "map_origin"), 0)->valuedouble - 4.8) < 1e-6 &&
           fabs(cJSON_GetArrayItem(get(m, "map_origin"), 1)->valuedouble - 3.8) < 1e-6);
    cJSON *point0 = cJSON_GetArrayItem(get(m, "path"), 0);
    assert(fabs(get(point0, "x")->valuedouble - 5.8) < 1e-6 &&
           fabs(get(point0, "y")->valuedouble - 2.8) < 1e-6);
    cJSON_Delete(m);
    /* Already consumed update flag must not hide the retained map or be changed. */
    unsigned char flag = 0, readback = 9;
    at(fd, 0x61ed68, &flag, 1);
    m = xstyle_active_cache(fd, p, 123);
    assert(m);
    cJSON_Delete(m);
    assert(pread(fd, &readback, 1, 0x61ed68) == 1 && readback == 0);
    putf(meta, 60, 0.1f);
    at(fd, 0x61ed24, meta, 68);
    m = xstyle_active_cache(fd, p, 123);
    assert(m && cJSON_IsFalse(get(m, "trajectory_available")));
    cJSON_Delete(m);
    putf(meta, 60, 0.05f);
    at(fd, 0x61ed24, meta, 68);
    assert(!xstyle_active_cache(fd, &navigation_profiles[0], 123));
    guard = 0;
    at(fd, 0x61e774, &guard, 1);
    assert(!xstyle_active_cache(fd, p, 123));
    guard = 1;
    at(fd, 0x61e774, &guard, 1);
    put32(meta, 28, 0x7fffff);
    at(fd, 0x61ed24, meta, 68);
    assert(!xstyle_active_cache(fd, p, 123));
    put32(meta, 28, 0x800030);
    putf(meta, 60, NAN);
    at(fd, 0x61ed24, meta, 68);
    assert(!xstyle_active_cache(fd, p, 123));
    putf(meta, 60, 0.05);
    put32(meta, 52, 2049);
    at(fd, 0x61ed24, meta, 68);
    assert(!xstyle_active_cache(fd, p, 123));
    put32(meta, 52, 8);
    at(fd, 0x61ed24, meta, 68);
    path[0] = NAN;
    at(fd, 0x801000, path, sizeof path);
    m = xstyle_active_cache(fd, p, 123);
    assert(m && cJSON_IsFalse(get(m, "trajectory_available")) &&
           cJSON_GetArraySize(get(m, "path")) == 0);
    cJSON_Delete(m);
    put32(t, 16, 0x802001);
    at(fd, 0x629328, t, 36);
    m = xstyle_active_cache(fd, p, 123);
    assert(m && cJSON_IsFalse(get(m, "trajectory_available")));
    cJSON_Delete(m);
    /* Relocation is explicitly independent of the active grid and saved ID. */
    unsigned char pose[28] = {0};
    pose[1] = pose[2] = 1;
    putf(pose, 4, 2);
    putf(pose, 8, -3);
    putf(pose, 12, 3);
    putf(pose, 24, 0.5);
    at(fd, 0x61b768, &guard, 1);
    at(fd, 0x61bcd8, pose, 28);
    cJSON *r = xstyle_relocation_cache(fd);
    assert(r && cJSON_IsTrue(get(r, "pose_available")) &&
           cJSON_IsFalse(get(r, "saved_map_aligned")));
    cJSON *rp = get(r, "pose");
    assert(number(rp, "x") == 2 && number(rp, "y") == -3 &&
           fabs(get(rp, "heading")->valuedouble - (3.5 - 2 * acos(-1))) < 1e-6);
    cJSON_Delete(r);
    pose[2] = 0;
    at(fd, 0x61bcd8, pose, 28);
    r = xstyle_relocation_cache(fd);
    assert(r && cJSON_IsFalse(get(r, "pose_available")) && cJSON_IsNull(get(r, "pose")));
    cJSON_Delete(r);
    pose[2] = 1;
    putf(pose, 4, INFINITY);
    at(fd, 0x61bcd8, pose, 28);
    r = xstyle_relocation_cache(fd);
    assert(r && cJSON_IsFalse(get(r, "pose_available")));
    cJSON_Delete(r);
    guard = 0;
    at(fd, 0x61b768, &guard, 1);
    assert(!xstyle_relocation_cache(fd));
    /* Config cache needs both complete buffers, not the unrelated status flag. */
    m = cJSON_Parse("{\"source\":\"xstyle_navigation_cache\",\"resolution_m\":0.1,\"map_origin\":["
                    "4.5,3.25],\"zones\":[]}");
    assert(!cached_xstyle_zones(m, fd));
    uint32_t wp = 0x810000, pp = 0x811000;
    unsigned char wall[20] = {0}, poly[36] = {0};
    put32(wall, 0, 1);
    putf(wall, 4, -4);
    putf(wall, 8, 6);
    putf(wall, 12, 8);
    putf(wall, 16, -10);
    put32(poly, 0, 1);
    for (int j = 0; j < 8; j++)
        putf(poly, 4 + 4 * j, j * 2);
    at(fd, 0x45e44, &wp, 4);
    at(fd, wp, wall, sizeof wall);
    assert(!cached_xstyle_zones(m, fd));
    at(fd, 0x45e48, &pp, 4);
    at(fd, pp, poly, sizeof poly);
    assert(cached_xstyle_zones(m, fd));
    cJSON *zs = get(m, "zones"), *w = cJSON_GetArrayItem(zs, 0),
          *pt = cJSON_GetArrayItem(get(w, "points"), 0);
    assert(cJSON_GetArraySize(zs) == 2 && cJSON_IsFalse(get(w, "read_only")) &&
           cJSON_IsFalse(get(cJSON_GetArrayItem(zs, 1), "can_mop")));
    assert(fabs(get(pt, "x")->valuedouble - 2.5) < 1e-6 &&
           fabs(get(pt, "y")->valuedouble - 0.25) < 1e-6);
    putf(poly, 4, NAN);
    at(fd, pp, poly, sizeof poly);
    assert(!cached_xstyle_zones(m, fd) && get(m, "zones") == zs);
    put32(poly, 0, 65);
    at(fd, pp, poly, sizeof poly);
    assert(!cached_xstyle_zones(m, fd));
    put32(poly, 0, 0);
    put32(wall, 0, 0);
    at(fd, pp, poly, sizeof poly);
    at(fd, wp, wall, sizeof wall);
    assert(cached_xstyle_zones(m, fd) && cJSON_GetArraySize(get(m, "zones")) == 0);
    cJSON_Delete(m);
    assert(ftruncate(fd, 0x61ed24 + 40) == 0);
    assert(!xstyle_active_cache(fd, p, 123));
    close(fd);
    puts("X-Style active raster, trajectory and separate relocation fixtures: PASS");
    return 0;
}

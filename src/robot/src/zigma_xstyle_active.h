/* Exact X-Style CommVSLAM cache: singleton 0x3ca84, getter 0x6ca6c,
 * setter 0x6cbb4, sender 0x45b0c. App path conversion 0x1aa84 swaps and
 * negates axes. Native app map origin uses tenths, not whole-cell truncation.
 * Helpers from zigma_issue15_active.h validate bytes, not firmware addresses.
 * Never consume the native update byte or call its locking getter. */
static cJSON *xstyle_active_cache(int fd, const struct navigation_profile *profile,
                                  unsigned long long generation) {
    if (!profile ||
        strcmp(profile->sha256, "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade"))
        return NULL;
    unsigned char guard = 0, again = 0, meta[68], check[68], trajectory[36], tcheck[36];
    const uint32_t map_address = 0x61e780 + 0x5a4, trajectory_address = 0x629328;
    if (!memory_read(fd, 0x61e774, &guard, 1) || guard != 1 ||
        !memory_read(fd, map_address, meta, sizeof meta) ||
        !memory_read(fd, trajectory_address, trajectory, sizeof trajectory))
        return NULL;
    uint32_t w = issue15_u32(meta + 52), h = issue15_u32(meta + 56);
    double res = issue15_float(meta + 60), ox = issue15_float(meta + 44),
           oy = issue15_float(meta + 48);
    size_t bytes = 0, points = 0, types = 0;
    if (w < 3 || h < 3 || w > 2048 || h > 2048 || w * h > 409556 || !isfinite(res) || res < 0.001 ||
        res > 1 || !isfinite(ox) || !isfinite(oy) || ox < 0 || oy < 0 || ox > w || oy > h ||
        !issue15_vector(meta + 24, 1, 409556, &bytes) || bytes != w * h)
        return NULL;
    /* App trajectory conversion uses a fixed 20 cells/metre. Only align it
     * to a 5-cm raster until other native resolutions have been traced. */
    bool trajectory_valid =
        fabs(res - 0.05) < 1e-6 && issue15_vector(trajectory, 8, 262144, &points) &&
        issue15_vector(trajectory + 12, 1, 32768, &types) && types == points / 8;
    if (!trajectory_valid)
        points = types = 0;
    unsigned char *raster = malloc(bytes), *rcheck = malloc(bytes),
                  *pathdata = malloc(points ? points : 1), *pcheck = malloc(points ? points : 1),
                  *kinds = malloc(types ? types : 1), *kcheck = malloc(types ? types : 1);
    cJSON *o = NULL;
    if (!raster || !rcheck || !pathdata || !pcheck || !kinds || !kcheck)
        goto done;
    if (!memory_read(fd, issue15_u32(meta + 24), raster, bytes) ||
        (points && (!memory_read(fd, issue15_u32(trajectory), pathdata, points) ||
                    !memory_read(fd, issue15_u32(trajectory + 12), kinds, types))) ||
        !memory_read(fd, issue15_u32(meta + 24), rcheck, bytes) ||
        (points && (!memory_read(fd, issue15_u32(trajectory), pcheck, points) ||
                    !memory_read(fd, issue15_u32(trajectory + 12), kcheck, types))) ||
        !memory_read(fd, map_address, check, sizeof check) ||
        !memory_read(fd, trajectory_address, tcheck, sizeof tcheck) ||
        !memory_read(fd, 0x61e774, &again, 1) || again != guard ||
        memcmp(meta, check, sizeof meta) || memcmp(trajectory, tcheck, sizeof trajectory) ||
        memcmp(raster, rcheck, bytes) || memcmp(pathdata, pcheck, points) ||
        memcmp(kinds, kcheck, types))
        goto done;
    /* Match the native app's MapOrigin and PointData frame (not the saved file
     * frame or the planner's one-cell-offset integer transform). */
    ox = truncf((float)ox * 10.f) / 10.;
    oy = truncf(((float)h - (float)oy) * 10.f) / 10.;
    o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "available", true);
    cJSON_AddStringToObject(o, "source", "xstyle_navigation_cache");
    cJSON_AddStringToObject(o, "freshness", "unknown");
    cJSON_AddBoolToObject(o, "live", false);
    cJSON_AddNullToObject(o, "measured_at");
    cJSON_AddNumberToObject(o, "snapshot_read_at", time(NULL));
    cJSON_AddNumberToObject(o, "width", w);
    cJSON_AddNumberToObject(o, "height", h);
    cJSON_AddNumberToObject(o, "resolution_m", res);
    double origin[] = {ox, oy};
    cJSON_AddItemToObject(o, "map_origin", cJSON_CreateDoubleArray(origin, 2));
    char frame[160];
    snprintf(frame, sizeof frame, "xstyle:%llu:%u:%u:%.9g:%.9g:%.9g", generation, w, h, ox, oy,
             res);
    cJSON_AddStringToObject(o, "map_id", frame);
    cJSON_AddNullToObject(o, "saved_file_id");
    cJSON_AddStringToObject(o, "warning",
                            "Active navigation map and cached trajectory; measurement time "
                            "unknown. Heading and saved-map alignment are unavailable.");
    cJSON *cells = cJSON_AddArrayToObject(o, "cells");
    for (size_t i = 0; i < bytes; i++)
        cJSON_AddItemToArray(cells, cJSON_CreateNumber(raster[i] < 120   ? 1
                                                       : raster[i] < 130 ? 3
                                                                         : 0));
    cJSON_AddArrayToObject(o, "zones");
    cJSON *path = cJSON_AddArrayToObject(o, "path");
    bool valid = true;
    for (size_t i = 0; i < points; i += 8) {
        double x, y;
        if (!issue15_grid_point(issue15_float(pathdata + i), issue15_float(pathdata + i + 4), ox,
                                oy, res, w, h, &x, &y)) {
            valid = false;
            break;
        }
        cJSON *p = cJSON_CreateObject();
        cJSON_AddNumberToObject(p, "x", x);
        cJSON_AddNumberToObject(p, "y", y);
        cJSON_AddNumberToObject(p, "native_type", kinds[i / 8]);
        cJSON_AddItemToArray(path, p);
    }
    if (!valid) {
        replace_value(o, "path", cJSON_CreateArray());
        path = get(o, "path");
    }
    cJSON_AddBoolToObject(o, "trajectory_available", valid && points > 0);
    /* The third publisher word has not been traced to a heading producer.
     * Do not convert it into a map pose or reuse the separate relocation frame. */
    cJSON_AddBoolToObject(o, "position_available", false);
done:
    free(raster);
    free(rcheck);
    free(pathdata);
    free(pcheck);
    free(kinds);
    free(kcheck);
    return o;
}

static bool xstyle_navigation(void) {
    const struct navigation_profile *p = nav_pid ? navigation_profile_process(nav_pid) : NULL;
    return p &&
           !strcmp(p->sha256, "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade");
}

static cJSON *read_xstyle_active(void) {
    cJSON *o = NULL;
    char file[64];
    unsigned long long generation = zigma_start_ticks(nav_pid);
    if (generation && zigma_native_process(nav_pid, "/root/hoslam/demo_rplidar")) {
        snprintf(file, sizeof file, "/proc/%d/mem", nav_pid);
        int fd = open(file, O_RDONLY | O_CLOEXEC);
        if (fd >= 0) {
            o = xstyle_active_cache(fd, navigation_profile_process(nav_pid), generation);
            close(fd);
        }
        if (generation != zigma_start_ticks(nav_pid)) {
            cJSON_Delete(o);
            o = NULL;
        }
    }
    if (o) {
        cJSON_AddNumberToObject(o, "native_pid", nav_pid);
        cJSON_AddNumberToObject(o, "native_start_ticks", (double)generation);
        cJSON_AddNumberToObject(o, "snapshot_monotonic_ms", core_clock_ms());
    } else {
        o = cJSON_CreateObject();
        cJSON_AddBoolToObject(o, "available", false);
        cJSON_AddStringToObject(o, "source", "xstyle_navigation_cache");
        cJSON_AddStringToObject(o, "reason", "active_map_unavailable");
    }
    return o;
}

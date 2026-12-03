/* Issue15 only: CommVSLAM::GetMap (0x209a60), MapSenderThread (0x1d9d14)
 * and its producer in main (0x1cf532..0x1cf6f8). Read-only snapshots; never
 * consume the native updated flag, semaphore or queue. See docs/ISSUE15-MAP.md. */
static uint32_t issue15_u32(const unsigned char *p) {
    uint32_t v;
    memcpy(&v, p, 4);
    return v;
}

static float issue15_float(const unsigned char *p) {
    float v;
    memcpy(&v, p, 4);
    return v;
}

static bool issue15_vector(const unsigned char *p, size_t stride, size_t limit, size_t *n) {
    uint32_t start = issue15_u32(p), end = issue15_u32(p + 4), cap = issue15_u32(p + 8);
    if (!start && !end && !cap) {
        *n = 0;
        return true;
    }
    if (start < 0x10000 || end < start || cap < end || cap >= 0xc0000000 ||
        (end - start) % stride || end - start > limit)
        return false;
    *n = end - start;
    return true;
}

static bool issue15_grid_point(double x, double y, double ox, double oy, double resolution, int w,
                               int h, double *gx, double *gy) {
    if (!isfinite(x) || !isfinite(y) || fabs(x) > 1000 || fabs(y) > 1000)
        return false;
    *gx = ox - y / resolution;
    *gy = oy - x / resolution;
    return *gx >= 0 && *gy >= 0 && *gx < w && *gy < h;
}

static cJSON *issue15_active_cache(int fd, const struct navigation_profile *profile,
                                   unsigned long long generation) {
    if (!profile ||
        strcmp(profile->sha256, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6"))
        return NULL;
    unsigned char guard = 0, again = 0, meta[68], check[68], trajectory[36], tcheck[36];
    const uint32_t map_address = 0x718fa0 + 0x5a4, trajectory_address = 0x71880c;
    if (!memory_read(fd, 0x718f90, &guard, 1) || guard != 1 ||
        !memory_read(fd, map_address, meta, sizeof meta) ||
        !memory_read(fd, trajectory_address, trajectory, sizeof trajectory))
        return NULL;
    uint32_t w = issue15_u32(meta + 52), h = issue15_u32(meta + 56);
    double res = issue15_float(meta + 60), ox = issue15_float(meta + 44),
           oy = issue15_float(meta + 48);
    size_t bytes = 0, points = 0, types = 0;
    if (w < 3 || h < 3 || w > 2048 || h > 2048 || w * h > 409556 || !isfinite(res) || res < 0.001 ||
        res > 1 || !isfinite(ox) || !isfinite(oy) || fabs(ox) > 2048 || fabs(oy) > 2048 ||
        !issue15_vector(meta + 24, 1, 409556, &bytes) || bytes != w * h)
        return NULL;
    bool trajectory_valid = issue15_vector(trajectory, 8, 262144, &points) &&
                            issue15_vector(trajectory + 12, 1, 32768, &types) &&
                            types == points / 8;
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
        !memory_read(fd, 0x718f90, &again, 1) || again != guard ||
        memcmp(meta, check, sizeof meta) || memcmp(trajectory, tcheck, sizeof trajectory) ||
        memcmp(raster, rcheck, bytes) || memcmp(pathdata, pcheck, points) ||
        memcmp(kinds, kcheck, types))
        goto done;
    /* Match the native app's MapOrigin and PointData frame (not the saved file
     * frame or the planner's one-cell-offset integer transform). */
    ox = trunc(ox);
    oy = trunc((double)h - oy);
    o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "available", true);
    cJSON_AddStringToObject(o, "source", "issue15_navigation_cache");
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
    snprintf(frame, sizeof frame, "issue15:%llu:%u:%u:%.9g:%.9g:%.9g", generation, w, h, ox, oy,
             res);
    cJSON_AddStringToObject(o, "map_id", frame);
    cJSON_AddNullToObject(o, "saved_file_id");
    cJSON_AddStringToObject(
        o, "warning",
        "Active navigation cache; measurement time unknown. Position and trajectory are cached. "
        "Saved-map alignment and no-go zones are unavailable.");
    cJSON *cells = cJSON_AddArrayToObject(o, "cells");
    for (size_t i = 0; i < bytes; i++)
        cJSON_AddItemToArray(cells, cJSON_CreateNumber(raster[i] < 120   ? 1
                                                       : raster[i] < 130 ? 3
                                                                         : 0));
    cJSON_AddArrayToObject(o, "zones");
    double dx = issue15_float(meta + 36), dy = issue15_float(meta + 40);
    if (isfinite(dx) && isfinite(dy) && dx > 0 && dy > 0 && dx < w && dy < h)
        point(o, "dock", dx, dy);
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
    if (valid && points) {
        double x, y, theta = issue15_float(trajectory + 32);
        if (isfinite(theta) && fabs(theta) <= 3.141593 &&
            issue15_grid_point(issue15_float(trajectory + 24), issue15_float(trajectory + 28), ox,
                               oy, res, w, h, &x, &y)) {
            cJSON *pose = cJSON_AddObjectToObject(o, "navigation_pose");
            for (const char **k = (const char *[]){"map_id", "width", "height", "map_origin",
                                                   "resolution_m", NULL};
                 *k; k++)
                cJSON_AddItemToObject(pose, *k, cJSON_Duplicate(get(o, *k), 1));
            cJSON_AddNumberToObject(pose, "x", x);
            cJSON_AddNumberToObject(pose, "y", y);
            cJSON_AddNumberToObject(pose, "heading", atan2(-cos(theta), -sin(theta)));
            cJSON_AddStringToObject(pose, "kind", "navigation_pose_cache");
            cJSON_AddStringToObject(pose, "frame", "map_grid");
            cJSON_AddStringToObject(pose, "source", "native_trajectory_publisher");
            cJSON_AddNumberToObject(pose, "cache_read_at", time(NULL));
            cJSON_AddNullToObject(pose, "measured_at");
            cJSON_AddBoolToObject(pose, "live", false);
        }
    }
    cJSON_AddBoolToObject(o, "position_available", get(o, "navigation_pose") != NULL);
done:
    free(raster);
    free(rcheck);
    free(pathdata);
    free(pcheck);
    free(kinds);
    free(kcheck);
    return o;
}

static bool issue15_navigation(void) {
    const struct navigation_profile *p = nav_pid ? navigation_profile_process(nav_pid) : NULL;
    return p &&
           !strcmp(p->sha256, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6");
}

static cJSON *read_issue15_active(void) {
    cJSON *o = NULL, *progress = NULL;
    char file[64];
    unsigned long long generation = zigma_start_ticks(nav_pid);
    if (generation && zigma_native_process(nav_pid, "/root/hoslam/demo_rplidar")) {
        snprintf(file, sizeof file, "/proc/%d/mem", nav_pid);
        int fd = open(file, O_RDONLY | O_CLOEXEC);
        if (fd >= 0) {
            const struct navigation_profile *p = navigation_profile_process(nav_pid);
            o = issue15_active_cache(fd, p, generation);
            progress = issue15_pose_progress(fd, p, generation, core_clock_ms());
            close(fd);
        }
        if (generation != zigma_start_ticks(nav_pid)) {
            cJSON_Delete(o);
            o = NULL;
            cJSON_Delete(progress);
            progress = NULL;
        }
    }
    if (o) {
        cJSON_AddNumberToObject(o, "native_pid", nav_pid);
        cJSON_AddNumberToObject(o, "native_start_ticks", (double)generation);
        cJSON_AddNumberToObject(o, "snapshot_monotonic_ms", core_clock_ms());
    }
    if (!o) {
        o = cJSON_CreateObject();
        cJSON_AddBoolToObject(o, "available", false);
        cJSON_AddStringToObject(o, "source", "issue15_navigation_cache");
        cJSON_AddStringToObject(o, "reason", "active_map_unavailable");
        cJSON_AddStringToObject(o, "warning",
                                "The firmware has not exposed a valid active map snapshot.");
    }
    if (progress) {
        cJSON_AddNumberToObject(progress, "native_pid", nav_pid);
        cJSON_AddNumberToObject(progress, "native_start_ticks", (double)generation);
        cJSON_AddItemToObject(o, "native_pose_reports", progress);
    } else
        cJSON_Delete(issue15_pose_progress(-1, NULL, 0, 0));
    return o;
}

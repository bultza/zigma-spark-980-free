/* Relocation singleton 0x40b60, pose getter 0x9b28c, result 0xa5ade.
 * Separate from MultipleMap's published ID and from the active raster frame. */
static cJSON *xstyle_relocation_cache(int fd) {
    unsigned char guard = 0, again = 0, a[28], b[28];
    if (!memory_read(fd, 0x61b768, &guard, 1) || guard != 1 ||
        !memory_read(fd, 0x61b770 + 0x568, a, sizeof a) ||
        !memory_read(fd, 0x61b770 + 0x568, b, sizeof b) || !memory_read(fd, 0x61b768, &again, 1) ||
        again != guard || memcmp(a, b, sizeof a) || a[1] > 1 || a[2] > 1)
        return NULL;
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "source", "native_relocation_cache");
    cJSON_AddBoolToObject(o, "map_valid", a[1] == 1);
    cJSON_AddBoolToObject(o, "result_valid", a[2] == 1);
    cJSON_AddBoolToObject(o, "live", false);
    cJSON_AddBoolToObject(o, "saved_map_aligned", false);
    cJSON_AddNullToObject(o, "measured_at");
    cJSON_AddNumberToObject(o, "cache_read_at", time(NULL));
    float x = issue15_float(a + 4), y = issue15_float(a + 8), theta = issue15_float(a + 12),
          correction = issue15_float(a + 24);
    bool valid = a[1] == 1 && a[2] == 1 && isfinite(x) && isfinite(y) && isfinite(theta) &&
                 isfinite(correction) && fabs(x) <= 1000 && fabs(y) <= 1000 && fabs(theta) <= 100 &&
                 fabs(correction) <= 100;
    cJSON_AddBoolToObject(o, "pose_available", valid);
    if (valid) {
        cJSON *p = cJSON_AddObjectToObject(o, "pose");
        cJSON_AddNumberToObject(p, "x", x);
        cJSON_AddNumberToObject(p, "y", y);
        cJSON_AddNumberToObject(
            p, "heading", atan2(sin((double)theta + correction), cos((double)theta + correction)));
        cJSON_AddStringToObject(p, "heading_unit", "radians");
        cJSON_AddStringToObject(p, "frame", "native_relocation");
    } else
        cJSON_AddNullToObject(o, "pose");
    return o;
}

/* X-Style MultipleMap singleton 0x9a970; employer getter 0x1478f4;
 * publisher 0x9aad4 -> 0x6887c. A retained native reference, not current
 * localization, a measured pose, or proof of alignment to a saved raster. */
static cJSON *xstyle_map_reference(int fd, const struct navigation_profile *profile) {
    if (!profile ||
        strcmp(profile->sha256, "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade"))
        return NULL;
    unsigned char guard = 0, again = 0;
    uint32_t id = 0, id_again = 0;
    if (!memory_read(fd, 0x6299e8, &guard, 1) || guard != 1 ||
        !memory_read(fd, 0x6299ec + 0x44, &id, 4) ||
        !memory_read(fd, 0x6299ec + 0x44, &id_again, 4) || !memory_read(fd, 0x6299e8, &again, 1) ||
        again != guard || id != id_again || !id || id > INT32_MAX)
        return NULL;
    cJSON *o = cJSON_CreateObject();
    char text[16];
    snprintf(text, sizeof text, "%u", id);
    cJSON_AddStringToObject(o, "id", text);
    cJSON_AddStringToObject(o, "source", "native_multiple_map_cache");
    cJSON_AddNullToObject(o, "saved_file_id");
    cJSON_AddBoolToObject(o, "saved_map_aligned", false);
    cJSON *relocation = xstyle_relocation_cache(fd);
    if (relocation)
        cJSON_AddItemToObject(o, "relocation", relocation);
    cJSON_AddNullToObject(o, "map_valid");
    cJSON_AddNullToObject(o, "relocalized");
    cJSON_AddBoolToObject(o, "pose_available", false);
    cJSON_AddNullToObject(o, "pose");
    cJSON_AddBoolToObject(o, "live", false);
    cJSON_AddNullToObject(o, "measured_at");
    cJSON_AddNumberToObject(o, "cache_read_at", time(NULL));
    return o;
}

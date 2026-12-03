/* Exact issue15 navigation image only. Relocation::Instance 0x1eaa30,
 * sendHistoryMapID 0x233f30 and GetCurrentLaserPosition 0x234248.
 * The published logical ID is NOT the MAP_<slot> file number.
 * No IPC, writes, guessed raster transform or live-measurement claim. */
static cJSON *issue15_spatial_cache(int fd, const struct navigation_profile *profile) {
    if (!profile ||
        strcmp(profile->sha256, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6"))
        return NULL;
    const uint32_t base = 0x718ae0, guard_address = 0x718ad8;
    unsigned char guard = 0, again = 0, a[28], b[28], reloc = 0, reloc_again = 0;
    uint32_t id = 0, id_again = 0;
    if (!memory_read(fd, guard_address, &guard, 1) || guard != 1 ||
        !memory_read(fd, base + 0xcc, a, sizeof a) || !memory_read(fd, base + 0x294, &id, 4) ||
        !memory_read(fd, base + 0x330, &reloc, 1) || !memory_read(fd, base + 0xcc, b, sizeof b) ||
        !memory_read(fd, base + 0x294, &id_again, 4) ||
        !memory_read(fd, base + 0x330, &reloc_again, 1) ||
        !memory_read(fd, guard_address, &again, 1) || again != guard || memcmp(a, b, sizeof a) ||
        id != id_again || reloc != reloc_again || a[1] > 1 || a[2] > 1 || reloc > 1 ||
        id > INT32_MAX)
        return NULL;
    cJSON *o = cJSON_CreateObject();
    char text[16];
    snprintf(text, sizeof text, "%u", id);
    cJSON_AddStringToObject(o, "id", text);
    cJSON_AddStringToObject(o, "source", "native_relocation_cache");
    cJSON_AddNullToObject(o, "saved_file_id");
    cJSON_AddBoolToObject(o, "saved_map_aligned", false);
    cJSON_AddBoolToObject(o, "map_valid", a[1] == 1);
    cJSON_AddBoolToObject(o, "relocalized", reloc == 1);
    cJSON_AddBoolToObject(o, "live", false);
    cJSON_AddNullToObject(o, "measured_at");
    cJSON_AddNumberToObject(o, "cache_read_at", time(NULL));
    /* Getter requires +0xce; require valid map and established logical reference
     * as well. Heading is wrap(theta + correction), matching the native getter. */
    float x, y, theta, correction;
    memcpy(&x, a + 4, 4);
    memcpy(&y, a + 8, 4);
    memcpy(&theta, a + 12, 4);
    memcpy(&correction, a + 24, 4);
    bool valid = id > 0 && a[1] == 1 && a[2] == 1 && reloc == 1 && isfinite(x) && isfinite(y) &&
                 isfinite(theta) && isfinite(correction) && fabs(x) <= 1000 && fabs(y) <= 1000 &&
                 fabs(theta) <= 100 && fabs(correction) <= 100;
    cJSON_AddBoolToObject(o, "pose_available", valid);
    if (valid) {
        cJSON *pose = cJSON_AddObjectToObject(o, "pose");
        cJSON_AddNumberToObject(pose, "x", x);
        cJSON_AddNumberToObject(pose, "y", y);
        cJSON_AddNumberToObject(
            pose, "heading",
            atan2(sin((double)theta + correction), cos((double)theta + correction)));
        cJSON_AddStringToObject(pose, "frame", "native_relocation");
        cJSON_AddStringToObject(pose, "heading_unit", "radians");
        cJSON_AddBoolToObject(pose, "live", false);
        cJSON_AddBoolToObject(pose, "saved_map_aligned", false);
    } else
        cJSON_AddNullToObject(o, "pose");
    return o;
}

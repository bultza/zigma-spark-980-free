/* Optional Issue15 diagnostic watermark. SendFloats channel 2 updates +0xc0
 * before the fused-pose cache is written; this is NOT a pose timestamp.
 * Never enable native debug, consume a queue, or promote cached poses to live. */
struct issue15_progress_state {
    bool valid, advanced;
    unsigned long long generation, last_read, lower_bound, upper_bound;
    uint32_t watermark;
};

static void issue15_progress_update(struct issue15_progress_state *s, bool valid,
                                    unsigned long long generation, uint32_t value,
                                    unsigned long long now) {
    if (!valid || !generation || !now) {
        memset(s, 0, sizeof *s);
        return;
    }
    if (!s->valid || s->generation != generation || now <= s->last_read || value < s->watermark) {
        *s = (struct issue15_progress_state){
            .valid = true, .generation = generation, .last_read = now, .watermark = value};
        return;
    }
    if (value > s->watermark) {
        s->advanced = true;
        s->lower_bound = s->last_read;
        s->upper_bound = now;
    }
    s->last_read = now;
    s->watermark = value;
}

static cJSON *issue15_pose_progress(int fd, const struct navigation_profile *p,
                                    unsigned long long generation, unsigned long long now) {
    static struct issue15_progress_state state;
    unsigned char guard = 0, again = 0;
    uint32_t value = 0, check = 0;
    bool valid =
        p &&
        !strcmp(p->sha256, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6") &&
        memory_read(fd, 0x77dfc0, &guard, 1) && guard == 1 &&
        memory_read(fd, 0x77df88, &value, 4) && memory_read(fd, 0x77df88, &check, 4) &&
        value == check && memory_read(fd, 0x77dfc0, &again, 1) && guard == again;
    issue15_progress_update(&state, valid, generation, value, now);
    if (!state.valid)
        return NULL;
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "source", "issue15_debug_pose_watermark");
    cJSON_AddNumberToObject(o, "raw_watermark", value);
    cJSON_AddStringToObject(o, "watermark_units", "unknown");
    cJSON_AddBoolToObject(o, "advance_observed", state.advanced);
    cJSON_AddBoolToObject(o, "progress_recent", state.advanced && now - state.lower_bound <= 15000);
    cJSON_AddBoolToObject(o, "pose_measurement_time_known", false);
    cJSON_AddNumberToObject(o, "snapshot_monotonic_ms", (double)now);
    if (state.advanced) {
        cJSON_AddNumberToObject(o, "advance_window_start_monotonic_ms", (double)state.lower_bound);
        cJSON_AddNumberToObject(o, "advance_window_end_monotonic_ms", (double)state.upper_bound);
        cJSON_AddNumberToObject(o, "advance_age_upper_bound_s",
                                (double)(now - state.lower_bound) / 1000);
    }
    return o;
}

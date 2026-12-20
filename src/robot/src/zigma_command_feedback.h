/* Protocol has no request ID: report state evidence without claiming causality. */
static double cf_clock(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static char *cf_boot(void) {
    char *s = read_file("/proc/sys/kernel/random/boot_id", 64);
    if (s)
        s[strcspn(s, "\r\n")] = 0;
    return s;
}

static void cf_begin(const char *action, cJSON *baseline) {
    cJSON *o = cJSON_CreateObject();
    setstr(o, "action", action);
    setstr(o, "phase", "pending");
    setstr(o, "baseline", str(baseline, "working_status", "unknown"));
    setstr(o, "baseline_error", str(baseline, "error", "unknown"));
    setnum(o, "dispatched_at", time(NULL));
    setnum(o, "dispatched_monotonic", cf_clock());
    char *boot = cf_boot();
    setstr(o, "boot_id", boot ? boot : "");
    free(boot);
    cJSON_DeleteItemFromObjectCaseSensitive(state, "command_feedback");
    cJSON_AddItemToObject(state, "command_feedback", o);
}

/* Spatial outcomes need a later full report. Reading the cache again is not
 * evidence that an area started or finished. Native reports carry no request ID. */
static double cf_number(cJSON *o, const char *key, double fallback) {
    cJSON *v = get(o, key);
    return cJSON_IsNumber(v) && isfinite(v->valuedouble) ? v->valuedouble : fallback;
}

static const char *cf_spatial_phase(cJSON *o, cJSON *status, double now) {
    const char *action = str(o, "action", ""), *work = str(status, "working_status", "unknown");
    double sent = cf_number(o, "dispatched_monotonic", 0),
           receipt = cf_number(status, "core_report_received_monotonic_ms", 0) / 1000;
    bool after = cJSON_IsTrue(get(status, "complete_status_report")) &&
                 cJSON_IsTrue(get(status, "core_active")) &&
                 cJSON_IsTrue(get(status, "core_report_matches_cache")) && receipt > sent &&
                 receipt <= now && now - receipt <= 30;
    if (!after)
        return (now - sent > 3600 || (now - sent > 60 && !cJSON_IsTrue(get(o, "started"))))
                   ? "unconfirmed_timeout"
                   : NULL;
    const char *error = str(status, "error", "unknown");
    if (strcmp(error, "NoError") && strcmp(error, "unknown"))
        return "error_reported";
    if (!strcmp(action, "area_clean")) {
        if (!cJSON_IsTrue(get(o, "started")) && !strcmp(work, "PlanningRect")) {
            setbool(o, "started", true);
            setnum(o, "started_report", receipt);
            return "running_reported";
        }
        if (cJSON_IsTrue(get(o, "started")) && receipt > cf_number(o, "started_report", now)) {
            if (!strcmp(work, "CleanDone"))
                return "completion_reported";
            if (!strcmp(work, "Standby") || !strcmp(work, "PileCharging") ||
                !strcmp(work, "DirCharging") || !strcmp(work, "BackCharging"))
                return "ended_unconfirmed";
        }
    } else {
        cJSON *pose = get(status, "navigation_pose"), *target = get(o, "target"),
              *context = get(target, "map_context"), *initial = get(o, "initial_pose");
        const char *keys[] = {"map_id", "width", "height", "map_origin"};
        bool same = cJSON_IsObject(pose) && cJSON_IsObject(context) && cJSON_IsObject(initial);
        for (int i = 0; i < 4 && same; i++)
            same = get(pose, keys[i]) && get(context, keys[i]) && get(initial, keys[i]) &&
                   cJSON_Compare(get(pose, keys[i]), get(context, keys[i]), 1) &&
                   cJSON_Compare(get(pose, keys[i]), get(initial, keys[i]), 1);
        if (same && cf_number(pose, "cache_read_at", 0) >= cf_number(o, "dispatched_at", 0) &&
            cf_number(pose, "cache_read_at", 0) <= cf_number(status, "server_time", 0) &&
            cf_number(status, "server_time", 0) - cf_number(pose, "cache_read_at", 0) <= 15) {
            cJSON *origin = get(context, "map_origin");
            double tx;
            /* Origin is an array of scalars. */
            cJSON *ox = cJSON_GetArrayItem(origin, 0), *oy = cJSON_GetArrayItem(origin, 1);
            tx = cf_number(target, "x", NAN) + (cJSON_IsNumber(ox) ? ox->valuedouble : NAN);
            double ty = cf_number(target, "y", NAN) + (cJSON_IsNumber(oy) ? oy->valuedouble : NAN);
            double res = cf_number(pose, "resolution_m", 0), x = cf_number(pose, "x", NAN),
                   y = cf_number(pose, "y", NAN);
            if (res > 0 && res <= 1 && isfinite(x) && isfinite(y) &&
                hypot(x - cf_number(initial, "x", NAN), y - cf_number(initial, "y", NAN)) * res >=
                    0.05 &&
                hypot(x - tx, y - ty) * res <= 0.15 &&
                (!strcmp(work, "Standby") || !strcmp(work, "Pause") ||
                 !strcmp(work, "CleanDone"))) {
                return cJSON_IsTrue(get(pose, "live")) &&
                               cf_number(pose, "measured_at", 0) >
                                   cf_number(o, "dispatched_at", 0) &&
                               cf_number(pose, "measured_at", 0) <=
                                   cf_number(status, "server_time", 0) &&
                               cf_number(status, "server_time", 0) -
                                       cf_number(pose, "measured_at", 0) <=
                                   15
                           ? "arrival_observed"
                           : "target_cache_observed";
            }
        }
    }
    return now - sent > 3600 ? "unconfirmed_timeout" : NULL;
}

static void cf_view(cJSON *status) {
    if (!cJSON_IsObject(status))
        return;
    cJSON *o = get(state, "command_feedback");
    if (!cJSON_IsObject(o))
        return;
    if (!strcmp(str(o, "phase", ""), "pending") ||
        !strcmp(str(o, "phase", ""), "running_reported")) {
        const char *phase = NULL, *work = str(status, "working_status", "unknown"),
                   *action = str(o, "action", "");
        const cJSON *mono = get(o, "dispatched_monotonic");
        double sent = cJSON_IsNumber(mono) ? mono->valuedouble : 0, now = cf_clock();
        char *boot = cf_boot();
        if (!boot || strcmp(boot, str(o, "boot_id", "")) || now < sent)
            phase = "interrupted";
        else if (!strcmp(action, "area_clean") || !strcmp(action, "goto"))
            phase = cf_spatial_phase(o, status, now);
        else if (now - sent >= 60)
            phase = "unconfirmed_timeout";
        else {
            const cJSON *arrival = get(status, "core_report_received_monotonic_ms");
            bool after = cJSON_IsTrue(get(status, "core_active")) &&
                         cJSON_IsTrue(get(status, "core_report_matches_cache")) &&
                         cJSON_IsTrue(get(status, "complete_status_report")) &&
                         cJSON_IsNumber(arrival) && arrival->valuedouble / 1000 > sent &&
                         arrival->valuedouble / 1000 <= now;
            if (!after)
                after = cJSON_IsTrue(get(status, "fresh")) &&
                        num(status, "observed_at", 0) > num(o, "dispatched_at", 0);
            if (after) {
                const char *error = str(status, "error", "unknown");
                if (strcmp(error, "NoError") && strcmp(error, "unknown") &&
                    strcmp(error, str(o, "baseline_error", "unknown")))
                    phase = "error_reported";
                bool expected = (!strcmp(action, "pause") &&
                                 (!strcmp(work, "Pause") || !strcmp(work, "Standby"))) ||
                                (!strcmp(action, "dock") &&
                                 (!strcmp(work, "BackCharging") || !strcmp(work, "PileCharging") ||
                                  !strcmp(work, "DirCharging"))) ||
                                ((!strcmp(action, "clean") || !strcmp(action, "resume")) &&
                                 (!strcmp(work, "AutoClean") || !strcmp(work, "SpotClean") ||
                                  !strcmp(work, "SelectClean") || !strcmp(work, "PlanningRect"))) ||
                                (!strcmp(action, "room_clean") &&
                                 (!strcmp(work, "SelectClean") || !strcmp(work, "AutoClean")));
                if (!phase && expected && strcmp(work, str(o, "baseline", "unknown")))
                    phase = "expected_state_reported";
            }
        }
        free(boot);
        if (phase && strcmp(phase, str(o, "phase", ""))) {
            setstr(o, "phase", phase);
            setnum(o, !strcmp(phase, "running_reported") ? "started_at" : "resolved_at",
                   time(NULL));
            event("command",
                  !strcmp(phase, "expected_state_reported")
                      ? "Robot reported the requested state after dispatch"
                  : !strcmp(phase, "error_reported")   ? "Robot reported an error after dispatch"
                  : !strcmp(phase, "running_reported") ? "Area cleaning reported after dispatch"
                  : !strcmp(phase, "completion_reported")
                      ? "Cleaning completion reported after area start"
                  : !strcmp(phase, "arrival_observed") ? "Fresh position observed at destination"
                  : !strcmp(phase, "target_cache_observed")
                      ? "Cached position near destination; physical arrival unconfirmed"
                      : "Command completion unconfirmed; no automatic retry");
            save_state();
        }
    }
    cJSON_AddItemToObject(status, "command_feedback", cJSON_Duplicate(o, 1));
}

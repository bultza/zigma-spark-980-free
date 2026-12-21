/* Metadata-only archive: bounded flash usage, independent of Telegram delivery.
 * Repeated persistence of the same session replaces its snapshot. */
static bool report_archive(cJSON *report) {
    double id = num(report, "session_id", 0);
    if (id <= 0)
        id = num(report, "created", 0);
    if (id <= 0)
        return false;
    char file[1024];
    path(file, sizeof file, "cleaning-reports.json");
    cJSON *all = tg_read(file, 512 * 1024);
    if (!all)
        all = cJSON_CreateArray();
    if (!cJSON_IsArray(all)) {
        cJSON_Delete(all);
        return false;
    }
    cJSON *entry;
    int index = 0;
    cJSON_ArrayForEach(entry, all) {
        double prior = num(entry, "session_id", 0);
        if (prior <= 0)
            prior = num(entry, "created", 0);
        if (prior == id)
            break;
        index++;
    }
    if (entry && cJSON_Compare(entry, report, 1)) {
        cJSON_Delete(all);
        return true;
    }
    if (entry)
        cJSON_ReplaceItemInArray(all, index, cJSON_Duplicate(report, 1));
    else
        cJSON_AddItemToArray(all, cJSON_Duplicate(report, 1));
    while (cJSON_GetArraySize(all) > 256)
        cJSON_DeleteItemFromArray(all, 0);
    char *json = cJSON_PrintUnformatted(all);
    bool ok = json && atomic_write(file, json);
    free(json);
    cJSON_Delete(all);
    return ok;
}

/* Keep only the latest generated report. Alternate image slots so a failed
 * metadata commit never pairs an old caption with a newer cleaning map. */
static bool tg_report_store(cJSON *job) {
    if (!*data_dir)
        return false;
    char meta[1024], photo[1024];
    path(meta, sizeof meta, "telegram-report.json");
    cJSON *old = tg_read(meta, 4096);
    int slot = num(old, "slot", 0) == 0 ? 1 : 0;
    cJSON_Delete(old);
    char basename[40];
    snprintf(basename, sizeof basename, "telegram-report-%d.png", slot);
    path(photo, sizeof photo, basename);
    cJSON *report = cJSON_CreateObject();
    setstr(report, "text", str(job, "text", ""));
    setnum(report, "created", num(job, "created", time(NULL)));
    setnum(report, "slot", slot);
    setnum(report, "session_id", num(job, "session_id", 0));
    setbool(report, "partial_report", cJSON_IsTrue(get(job, "partial_report")));
    setnum(report, "finish_at", num(job, "finish_at", 0));
    const char *fields[] = {"clean_area_m2", "clean_time_s", "battery_level", NULL};
    for (int i = 0; fields[i]; i++)
        if (cJSON_IsNumber(get(job, fields[i])))
            setnum(report, fields[i], get(job, fields[i])->valuedouble);
    size_t size = 0;
    unsigned char *bytes = binary_read(str(job, "photo", ""), 4 * 1024 * 1024, &size);
    bool image = bytes && binary_write(photo, bytes, size, false);
    free(bytes);
    setbool(report, "image", image);
    char *json = cJSON_PrintUnformatted(report);
    bool ok = json && atomic_write(meta, json);
    free(json);
    if (ok)
        ok = report_archive(report);
    cJSON_Delete(report);
    if (ok) {
        snprintf(basename, sizeof basename, "telegram-report-%d.png", 1 - slot);
        path(photo, sizeof photo, basename);
        unlink(photo);
    }
    return ok;
}

static bool tg_report_enqueue(void) {
    char meta[1024];
    path(meta, sizeof meta, "telegram-report.json");
    cJSON *report = tg_read(meta, 4096);
    if (!report || !*str(report, "text", "")) {
        cJSON_Delete(report);
        return false;
    }
    char dated[1200], stamp[80] = "Unknown";
    time_t created = (time_t)num(report, "created", 0);
    struct tm local;
    if (created > 0 && localtime_r(&created, &local))
        strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S %Z", &local);
    const char *body = str(report, "text", "");
    /* Older reports contain the historical robot name; strip only recognized
     * report-title prefixes, even if the user has since renamed the robot. */
    const char *separator = strstr(body, " · ");
    if (separator && (!strncmp(separator + 4, "Cleaning finished", 17) ||
                      !strncmp(separator + 4, "Partial cleaning report", 23) ||
                      !strncmp(separator + 4, tg_phrase("Cleaning finished"), strlen(tg_phrase("Cleaning finished"))) ||
                      !strncmp(separator + 4, tg_phrase("Partial cleaning report · Returning to dock / charging; completion not confirmed"), strlen(tg_phrase("Partial cleaning report · Returning to dock / charging; completion not confirmed")))))
        body = separator + 4;
    char compact[1000];
    cJSON *area = get(report, "clean_area_m2"), *seconds = get(report, "clean_time_s");
    int battery = num(report, "battery_level", -1);
    if (battery < 0) {
        const char *old = strstr(body, "Battery ");
        if (old && sscanf(old, "Battery %d%%", &battery) != 1)
            battery = -1;
    }
    if (cJSON_IsNumber(area) && cJSON_IsNumber(seconds)) {
        bool feet = !strcmp(str(state, "area_unit", "m2"), "ft2");
        const char *title = cJSON_IsTrue(get(report, "partial_report"))
                                ? "Partial cleaning report · Returning to dock / charging; completion not confirmed"
                                : "Cleaning finished";
        if (battery >= 0 && battery <= 100)
            snprintf(compact, sizeof compact, tg_phrase("%s\n%.1f %s · %.0f min · Battery %d%%"),
                     tg_phrase(title), area->valuedouble * (feet ? 10.7639104 : 1),
                     feet ? "ft²" : "m²", seconds->valuedouble / 60, battery);
        else
            snprintf(compact, sizeof compact, tg_phrase("%s\n%.1f %s · %.0f min"),
                     tg_phrase(title), area->valuedouble * (feet ? 10.7639104 : 1),
                     feet ? "ft²" : "m²", seconds->valuedouble / 60);
    } else if (strstr(body, "Statistics unavailable"))
        snprintf(compact, sizeof compact, "%s\n%s",
                 tg_phrase(cJSON_IsTrue(get(report, "partial_report"))
                               ? "Partial cleaning report · Returning to dock / charging; completion not confirmed"
                               : "Cleaning finished"), tg_phrase("Statistics unavailable"));
    else
        snprintf(compact, sizeof compact, "%s", body);
    char footer[100];
    snprintf(footer, sizeof footer, "\n%s", tg_phrase("Recorded map and route"));
    size_t len = strlen(compact), tail = strlen(footer);
    if (len >= tail && !strcmp(compact + len - tail, footer))
        compact[len - tail] = 0;
    snprintf(dated, sizeof dated, tg_phrase("Report date: %s\n%.950s"), stamp, compact);
    if (!tg_enqueue(dated, 0)) {
        cJSON_Delete(report);
        return false;
    }
    cJSON *job = cJSON_GetArrayItem(tg_queue, cJSON_GetArraySize(tg_queue) - 1);
    if (cJSON_IsTrue(get(report, "image"))) {
        char filename[40], source[1024], dest[512], id[33];
        snprintf(filename, sizeof filename, "telegram-report-%d.png",
                 num(report, "slot", 0) == 1 ? 1 : 0);
        path(source, sizeof source, filename);
        size_t size;
        unsigned char *bytes = binary_read(source, 4 * 1024 * 1024, &size);
        if (bytes && tg_temp() && tg_random(id)) {
            snprintf(filename, sizeof filename, "%s.png", id);
            tg_file(dest, sizeof dest, filename);
            if (binary_write(dest, bytes, size, false))
                setstr(job, "photo", dest);
        }
        free(bytes);
    }
    cJSON_Delete(report);
    return true;
}

/* A previous partial report suppresses only a completion whose inferred
 * cleaning interval overlaps that reported session, not every future finish. */
static bool tg_finish_already_reported(cJSON *status, time_t finish) {
    char file[1024];
    path(file, sizeof file, "telegram-report.json");
    cJSON *r = tg_read(file, 4096);
    bool same = num(r, "finish_at", 0) == finish;
    if (!same && tg_session_reported && cJSON_IsTrue(get(r, "partial_report"))) {
        time_t start = num(r, "session_id", 0), created = num(r, "created", 0);
        double seconds = num(status, "clean_time_s", 0);
        if (start > 0 && created > 0 && finish >= start) {
            if (seconds > 0 && seconds <= 7 * 86400) {
                double inferred = finish - seconds;
                same = inferred >= start - 120 && inferred <= created;
            } else
                same = finish >= created && finish - created <= 300;
        }
    }
    cJSON_Delete(r);
    return same;
}

#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

/* Store one vendor record whose file time is `stored` (UTC), then return its catalog row. */
static cJSON *native_row(const char *zone, const char *start, const char *end, const char *stored) {
    setenv("TZ", zone, 1);
    tzset();
    char dir[] = "/tmp/report-zone-XXXXXX", id[65], file[1200];
    assert(mkdtemp(dir));
    cJSON *event = cJSON_CreateObject(), *payload = cJSON_AddObjectToObject(event, "payload");
    setstr(payload, "CStartTime", start);
    setstr(payload, "CEndTime", end);
    setbool(payload, "CleanFinish", true);
    assert(zs_digest(payload, id));
    setstr(event, "event_id", id);
    setstr(event, "kind", "record");
    snprintf(file, sizeof file, "%s/record-%s.json", dir, id);
    char *raw = cJSON_PrintUnformatted(event);
    FILE *f = fopen(file, "w");
    assert(f && fputs(raw, f) >= 0 && !fclose(f));
    free(raw);
    cJSON_Delete(event);
    time_t when;
    assert(sessions_wall(stored, true, &when));
    struct timespec at[2] = {{.tv_sec = when}, {.tv_sec = when}};
    assert(!utimensat(AT_FDCWD, file, at, 0));
    core_records_dir = dir;
    cJSON *cat = zs_catalog(dir);
    assert(cat && cJSON_GetArraySize(get(cat, "items")) == 1);
    sessions_times(cat);
    cJSON *row = cJSON_DetachItemFromArray(get(cat, "items"), 0);
    cJSON_Delete(cat);
    core_records_dir = NULL;
    unlink(file);
    rmdir(dir);
    return row;
}

static void expect(cJSON *row, const char *start, const char *end, const char *basis) {
    assert(!strcmp(str(row, "started", ""), start));
    assert(!strcmp(str(row, "ended", ""), end));
    assert(!strcmp(str(row, "time_basis", ""), basis));
    cJSON_Delete(row);
}

static void test_zones(void) {
    const char *nl = "CET-1CEST,M3.5.0,M10.5.0/3", *ny = "EST5EDT,M3.2.0,M11.1.0";
    const char *utc = "native_utc_converted", *local = "robot_local_time",
               *unknown = "native_local_time_timezone_unknown";
    /* Issue04 robot, 16 Dec 2026: CEndTime 05:23, stored at 06:23 CET. */
    expect(native_row(nl, "2026-12-16 05:20", "2026-12-16 05:23", "2026-12-16 05:23"),
           "2026-12-16 06:20", "2026-12-16 06:23", utc);
    /* Summer offset and a run that crosses local midnight. */
    expect(native_row(nl, "2026-07-01 21:50", "2026-07-01 22:10", "2026-07-01 22:10"),
           "2026-07-01 23:50", "2026-07-02 00:10", utc);
    expect(native_row(ny, "2026-12-16 02:00", "2026-12-16 02:30", "2026-12-16 02:30"),
           "2026-12-15 21:00", "2026-12-15 21:30", utc);
    /* A vendor build that already writes local time stays as it is. */
    expect(native_row(nl, "2026-12-16 06:20", "2026-12-16 06:23", "2026-12-16 05:23"),
           "2026-12-16 06:20", "2026-12-16 06:23", local);
    expect(native_row("UTC0", "2026-12-16 05:20", "2026-12-16 05:23", "2026-12-16 05:23"),
           "2026-12-16 05:20", "2026-12-16 05:23", local);
    /* Copied, late or wrong-clock record: no proof, no change. */
    expect(native_row(nl, "2026-12-16 05:20", "2026-12-16 05:23", "2026-12-20 12:00"),
           "2026-12-16 05:20", "2026-12-16 05:23", unknown);
    setenv("TZ", "UTC0", 1);
    tzset();
}

int main(void) {
    test_zones();
    char folder[] = "/tmp/report-history-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    cJSON *r =
        cJSON_Parse("{\"session_id\":1795598706,\"created\":1795601357,\"finish_at\":1795601352,"
                    "\"text\":\"Cleaning finished\",\"clean_time_s\":1980,\"clean_area_m2\":34}");
    assert(report_archive(r));
    assert(report_archive(r));
    cJSON *cat = cJSON_CreateObject();
    cJSON_AddArrayToObject(cat, "items");
    sessions_local(cat);
    assert(cJSON_GetArraySize(get(cat, "items")) == 1);
    cJSON *row = cJSON_GetArrayItem(get(cat, "items"), 0);
    assert(num(row, "clean_time_s", 0) == 1980);
    assert(!strcmp(str(row, "source", ""), "local_report"));
    assert(!cJSON_IsTrue(get(row, "map_available")));
    /* Exact native interval takes precedence; no duplicate row. */
    sessions_local(cat);
    assert(cJSON_GetArraySize(get(cat, "items")) == 1);
    cJSON_Delete(cat);
    setbool(r, "partial_report", true);
    assert(report_archive(r));
    cat = cJSON_CreateObject();
    cJSON_AddArrayToObject(cat, "items");
    sessions_local(cat);
    row = cJSON_GetArrayItem(get(cat, "items"), 0);
    assert(!strcmp(str(row, "outcome", ""), "partial_reported"));
    cJSON_Delete(cat);
    cJSON_Delete(r);
    char file[1024];
    path(file, sizeof file, "cleaning-reports.json");
    unlink(file);
    rmdir(folder);
    puts("report history PASS: persistence, idempotency, native deduplication, partial status, "
         "report time zones");
    return 0;
}

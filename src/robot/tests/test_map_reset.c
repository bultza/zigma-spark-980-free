#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    cJSON *progress =
        cJSON_Parse("{\"source\":\"issue15_debug_pose_watermark\",\"snapshot_monotonic_ms\":2000,"
                    "\"advance_observed\":true,\"advance_window_start_monotonic_ms\":1000,"
                    "\"advance_window_end_monotonic_ms\":2000}");
    assert(issue15_progress_age(progress, 3000) && cJSON_IsTrue(get(progress, "progress_recent")) &&
           num(progress, "advance_age_upper_bound_s", 0) == 2);
    assert(issue15_progress_age(progress, 16500) &&
           !cJSON_IsTrue(get(progress, "progress_recent")));
    assert(!issue15_progress_age(progress, 17001));
    assert(!issue15_progress_age(progress, 1999));
    setnum(progress, "advance_window_end_monotonic_ms", 2001);
    assert(issue15_progress_age(progress, 3000) && !cJSON_IsTrue(get(progress, "progress_recent")));
    cJSON_Delete(progress);

    cJSON *p = cJSON_Parse("{\"operation\":\"restore\",\"phase\":\"dispatched\",\"id\":\"2\","
                           "\"at\":1000,\"native_confirmed\":true}");
    cJSON *m = cJSON_Parse("{\"available\":true,\"map_id\":\"10\",\"snapshot_read_at\":1600,"
                           "\"width\":2,\"height\":2,\"cells\":[0,1,2,3]}");
    cJSON *n = cJSON_Parse("{\"id\":\"10\"}");
    assert(restore_superseded(p, m, n, 2000));
    setnum(m, "snapshot_read_at", 1599);
    assert(!restore_superseded(p, m, n, 2000));
    setnum(m, "snapshot_read_at", 999);
    assert(!restore_superseded(p, m, n, 999999));
    setnum(m, "snapshot_read_at", 2001);
    assert(!restore_superseded(p, m, n, 2000));
    setnum(m, "snapshot_read_at", 1600);
    setstr(n, "id", "2");
    assert(!restore_superseded(p, m, n, 2000));
    setstr(n, "id", "0");
    setstr(m, "map_id", "0");
    assert(!restore_superseded(p, m, n, 2000));
    setstr(n, "id", "10");
    setstr(m, "map_id", "10");
    setbool(m, "available", false);
    assert(!restore_superseded(p, m, n, 2000));
    setbool(m, "available", true);
    setnum(m, "width", 1);
    assert(!restore_superseded(p, m, n, 2000));
    setnum(m, "width", 3);
    assert(!restore_superseded(p, m, n, 2000));
    setnum(m, "width", 2);
    setstr(p, "operation", "clear");
    assert(!restore_superseded(p, m, n, 2000));
    setstr(p, "operation", "restore");
    cJSON_DeleteItemFromObjectCaseSensitive(p, "native_confirmed");
    assert(restore_superseded(p, m, n, 2000));
    setstr(n, "id", "2");
    setstr(m, "map_id", "2");
    assert(restore_superseded(p, m, n, 2000));
    state = cJSON_CreateObject();
    cJSON_AddItemToObject(state, "map_reset_pending", p);
    assert(reset_waiting());
    setstr(p, "phase", "superseded");
    assert(!reset_waiting());
    assert(!get(p, "native_confirmed"));
    setstr(p, "phase", "restore_failed");
    assert(reset_waiting());
    setstr(p, "phase", "native_restored");
    assert(!reset_waiting());
    cJSON_Delete(state);
    cJSON_Delete(m);
    cJSON_Delete(n);
    puts("map reset PASS: later native-matching maps supersede old restores; timeout, "
         "stale/invalid/mismatched maps and clears stay guarded");
    return 0;
}

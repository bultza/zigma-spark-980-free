/* Synthetic reports only. No native processes, commands or robot access. */
#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    cJSON *o = cJSON_Parse(
        "{\"action\":\"area_clean\",\"dispatched_at\":100,\"dispatched_monotonic\":100}");
    cJSON *s = cJSON_Parse("{\"working_status\":\"Standby\",\"error\":\"NoError\",\"core_active\":"
                           "true,\"core_report_matches_cache\":true,\"complete_status_report\":"
                           "true,\"core_report_received_monotonic_ms\":101000}");
    assert(!cf_spatial_phase(o, s, 102));
    setstr(s, "working_status", "Relocation");
    assert(!cf_spatial_phase(o, s, 102));
    setstr(s, "working_status", "PlanningRect");
    setbool(s, "complete_status_report", false);
    assert(!cf_spatial_phase(o, s, 102));
    setbool(s, "complete_status_report", true);
    setnum(s, "core_report_received_monotonic_ms", 99000);
    assert(!cf_spatial_phase(o, s, 102));
    setnum(s, "core_report_received_monotonic_ms", 101000);
    assert(!strcmp(cf_spatial_phase(o, s, 102), "running_reported"));
    setstr(s, "working_status", "CleanDone");
    assert(!cf_spatial_phase(o, s, 102));
    setnum(s, "core_report_received_monotonic_ms", 103000);
    assert(!strcmp(cf_spatial_phase(o, s, 104), "completion_reported"));
    setstr(s, "working_status", "Standby");
    assert(!strcmp(cf_spatial_phase(o, s, 104), "ended_unconfirmed"));
    setbool(o, "started", false);
    assert(!strcmp(cf_spatial_phase(o, s, 4000), "unconfirmed_timeout"));
    setstr(o, "action", "goto");
    cJSON *target = cJSON_Parse("{\"x\":10,\"y\":20,\"map_context\":{\"map_id\":\"frame\","
                                "\"width\":100,\"height\":100,\"map_origin\":[40,50]}}");
    cJSON_AddItemToObject(o, "target", target);
    cJSON *pose = cJSON_Parse(
        "{\"map_id\":\"frame\",\"width\":100,\"height\":100,\"map_origin\":[40,50],\"x\":50,\"y\":"
        "70,\"resolution_m\":0.05,\"cache_read_at\":103,\"live\":false}");
    cJSON_AddItemToObject(s, "navigation_pose", pose);
    setnum(s, "server_time", 104);
    cJSON *initial = cJSON_Duplicate(pose, 1);
    cJSON_AddItemToObject(o, "initial_pose", initial);
    assert(!cf_spatial_phase(o, s, 104));
    setnum(initial, "x", 40);
    assert(!strcmp(cf_spatial_phase(o, s, 104), "target_cache_observed"));
    setbool(pose, "live", true);
    setnum(pose, "measured_at", 104);
    assert(!strcmp(cf_spatial_phase(o, s, 104), "arrival_observed"));
    setstr(pose, "map_id", "different");
    assert(!cf_spatial_phase(o, s, 104));
    setstr(pose, "map_id", "frame");
    setnum(pose, "measured_at", 99);
    assert(!strcmp(cf_spatial_phase(o, s, 104), "target_cache_observed"));
    cJSON_Delete(o);
    cJSON_Delete(s);
    puts("Spatial feedback: receipt ordering, actual area start, completion vs idle, cached vs "
         "measured arrival PASS");
    return 0;
}

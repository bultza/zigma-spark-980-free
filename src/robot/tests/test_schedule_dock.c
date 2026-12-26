#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    mode = "commands";
    control_bin = "/root/bin/zigmactl";
    state = cJSON_CreateObject();
    cJSON *jobs = cJSON_AddArrayToObject(state, "schedules");
    cJSON *dock = cJSON_CreateObject();
    cJSON_AddStringToObject(dock, "action", "dock");
    cJSON_AddStringToObject(dock, "time", "12:34");
    cJSON_AddBoolToObject(dock, "enabled", true);
    cJSON *days = cJSON_AddArrayToObject(dock, "days");
    cJSON_AddItemToArray(days, cJSON_CreateNumber(1));
    cJSON_AddItemToArray(jobs, dock);

    assert(direct_control(dock));
    char *cron = cron_block();
    assert(cron);
    assert(strstr(cron, "34 12 * * 1 /root/bin/zigmactl dock >/dev/null 2>&1"));
    assert(!strstr(cron, "--run-schedule"));

    cJSON *status = cJSON_CreateObject();
    setbool(status, "fresh", false);
    setbool(status, "cache_available", true);
    setbool(status, "local_link_active", true);
    assert(schedule_state_recent(status, true, false, false));
    assert(!schedule_state_recent(status, false, false, false));
    setbool(status, "local_link_active", false);
    assert(!schedule_state_recent(status, true, false, false));
    setbool(status, "fresh", true);
    assert(schedule_state_recent(status, true, false, false));
    cJSON_Delete(status);

    free(cron);
    cJSON_Delete(state);
    puts("Scheduled dock and restore freshness guards: PASS");
    return 0;
}

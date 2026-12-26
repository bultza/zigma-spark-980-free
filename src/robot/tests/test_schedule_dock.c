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

    free(cron);
    cJSON_Delete(state);
    puts("Scheduled dock uses zigmactl directly: PASS");
    return 0;
}

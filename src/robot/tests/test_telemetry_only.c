#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    /* Legacy map decoding must never prohibit command dispatch. */
    legacy_spatial = true;
    mode = "commands";
    char folder[] = "/tmp/legacy-control-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    char helper[512], log[512];
    snprintf(helper, sizeof helper, "%s/control", folder);
    snprintf(log, sizeof log, "%s/calls", folder);
    FILE *stub = fopen(helper, "w");
    assert(stub);
    fprintf(stub, "#!/bin/sh\nprintf '%%s %%s\\n' \"$1\" \"$2\" >> '%s'\n", log);
    fclose(stub);
    assert(!chmod(helper, 0700));
    control_bin = helper;
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    cJSON *body = cJSON_Parse("{\"fan_power\":2}");
    char err[200];
    assert(direct_control(body));
    assert(issue("clean", body, err, sizeof err));
    assert(issue("setfan", body, err, sizeof err));
    char calls[128] = {0};
    stub = fopen(log, "r");
    assert(stub);
    assert(fread(calls, 1, sizeof calls - 1, stub) > 0);
    fclose(stub);
    assert(!strcmp(calls, "clean 2\nsetfan 2\n"));
    cJSON_Delete(body);
    cJSON_Delete(state);
    state = NULL;
    unlink(helper);
    unlink(log);
    char filename[] = "/tmp/issue15-reference-age-XXXXXX";
    int f = mkstemp(filename);
    assert(f >= 0);
    close(f);
    status_file = filename;
    state = cJSON_CreateObject();
    time_t times[] = {time(NULL), time(NULL) - 60, time(NULL) + 60};
    for (size_t i = 0; i < 3; i++) {
        cJSON *raw = cJSON_CreateObject(),
              *ref = cJSON_AddObjectToObject(raw, "native_map_reference");
        cJSON_AddStringToObject(ref, "id", "1234");
        cJSON_AddNumberToObject(ref, "cache_read_at", times[i]);
        char *json = cJSON_PrintUnformatted(raw);
        assert(atomic_write(filename, json));
        free(json);
        cJSON_Delete(raw);
        cJSON *st = status_json();
        assert((get(st, "native_map_reference") != NULL) == (i == 0));
        assert(cJSON_IsTrue(get(get(st, "capabilities"), "basic_control")) &&
               cJSON_IsFalse(get(st, "telemetry_only")) && !get(st, "navigation_pose"));
        cJSON_Delete(st);
    }
    unlink(filename);
    status_file = NULL;
    cJSON_Delete(state);
    state = NULL;
    char mapname[] = "/tmp/issue15-active-api-XXXXXX";
    f = mkstemp(mapname);
    assert(f >= 0);
    close(f);
    map_file = mapname;
    const char *maps[] = {"{\"available\":true,\"source\":\"local_shm_snapshot\"}",
                          "{\"available\":true,\"source\":\"issue15_navigation_cache\",\"native_"
                          "pid\":999999,\"native_start_ticks\":1,\"snapshot_monotonic_ms\":1}",
                          "{\"available\":false,\"source\":\"issue15_navigation_cache\",\"reason\":"
                          "\"active_map_unavailable\"}"};
    for (size_t i = 0; i < 3; i++) {
        assert(atomic_write(mapname, maps[i]));
        cJSON *m = demo_map();
        assert(cJSON_IsFalse(get(m, "available")));
        cJSON_Delete(m);
    }
    const char *xmaps[] = {"{\"available\":true,\"source\":\"xstyle_navigation_cache\",\"native_"
                           "pid\":999999,\"native_start_ticks\":1,\"snapshot_monotonic_ms\":1}",
                           "{\"available\":false,\"source\":\"xstyle_navigation_cache\",\"reason\":"
                           "\"active_map_unavailable\"}"};
    for (size_t i = 0; i < 2; i++) {
        assert(atomic_write(mapname, xmaps[i]));
        cJSON *m = demo_map();
        assert(cJSON_IsFalse(get(m, "available")));
        if (i == 1)
            assert(!strcmp(str(m, "source", ""), "xstyle_navigation_cache"));
        cJSON_Delete(m);
    }
    cJSON *bad = cJSON_CreateObject();
    setstr(bad, "source", "xstyle_navigation_cache");
    setbool(bad, "available", true);
    setnum(bad, "native_pid", 1e100);
    setnum(bad, "native_start_ticks", 1);
    assert(!issue15_map_current(bad));
    setnum(bad, "native_pid", getpid());
    setnum(bad, "native_start_ticks", 1e100);
    assert(!issue15_map_current(bad));
    cJSON_Delete(bad);
    int pair[2];
    assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, pair));
    api(pair[0], "GET", "/api/map", "", "");
    shutdown(pair[0], SHUT_WR);
    char response[4096] = {0};
    assert(read(pair[1], response, sizeof response - 1) > 0);
    assert(strstr(response, "200 OK") && strstr(response, "active_map_unavailable") &&
           !strstr(response, "unsupported_firmware"));
    close(pair[0]);
    close(pair[1]);
    unlink(mapname);
    map_file = NULL;
    puts("Legacy spatial decoding preserves command dispatch and reference expiry: PASS");
    return 0;
}

/* Exercise real agent handlers with file fixtures and a local recording helper. */
#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>
#include "../src/zigma_app_profile.h"

static const char *map_fixture = "{\"available\":true,\"zones_available\":true,\"map_id\":\"11\","
                                 "\"width\":100,\"height\":100,\"map_origin\":[0,0],\"zones\":[]}";

static void check_case(const char *self, const char *profile, const char *work, bool area,
                       const char *error, int freshness, bool changed_map, bool expected) {
    /* Each child starts without a pending zone update or command receipt. */
    pid_t pid = fork();
    assert(pid >= 0);
    if (pid) {
        int result;
        assert(waitpid(pid, &result, 0) == pid);
        assert(WIFEXITED(result) && WEXITSTATUS(result) == 0);
        return;
    }
    alarm(10);
    char folder[] = "/tmp/geometry-dispatch-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    char map_path[512], status_path[512], log[512];
    snprintf(map_path, sizeof map_path, "%s/map.json", folder);
    snprintf(status_path, sizeof status_path, "%s/status.json", folder);
    snprintf(log, sizeof log, "%s/calls", folder);
    assert(!setenv("GEOMETRY_TEST_LOG", log, 1));
    assert(atomic_write(map_path, map_fixture));
    map_file = map_path;
    status_file = status_path;
    mode = "commands";
    area_bin = self;
    zones_bin = self;
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    cJSON *status = cJSON_CreateObject();
    setstr(status, "app_server_profile", profile);
    setstr(status, "working_status", work);
    setstr(status, "error", error);
    /* 0: fresh report; 1: cached with live link; 2: expired; 3: cached, stale link. */
    setnum(status, "observed_at", time(NULL) - (freshness == 0 ? 0 : 60));
    setnum(status, "cache_read_at", time(NULL) - (freshness == 2 ? 60 : 0));
    setnum(status, "local_link_received_at", time(NULL) - (freshness >= 2 ? 60 : 0));
    char *raw = cJSON_PrintUnformatted(status);
    assert(raw && atomic_write(status_path, raw));
    free(raw);
    cJSON_Delete(status);
    cJSON *body =
        cJSON_Parse("{\"operation\":\"add\",\"base_zones\":[],\"rect\":{\"x\":10,\"y\":10,"
                    "\"width\":4,\"height\":4},\"flags\":{\"can_clean\":false,\"can_mop\":false}}");
    cJSON_AddItemToObject(body, "map_context", cJSON_Parse(map_fixture));
    if (changed_map)
        setstr(get(body, "map_context"), "map_id", "old");
    char err[256] = {0};
    bool result = issue(area ? "area_clean" : "set_forbidden", body, err, sizeof err);
    if (result != expected)
        fprintf(stderr, "profile=%s state=%s area=%d freshness=%d error=%s: %s\n", profile, work,
                area, freshness, error, err);
    assert(result == expected);
    char *calls = read_file(log, 4096);
    assert((calls != NULL) == expected);
    if (expected)
        assert(!strcmp(calls, area ? "area\n" : "zones\n"));
    else
        assert(strstr(err, changed_map ? "map" : "idle robot") || strstr(err, "Map"));
    free(calls);
    cJSON_Delete(body);
    cJSON_Delete(state);
    DIR *dir = opendir(folder);
    assert(dir);
    struct dirent *entry;
    while ((entry = readdir(dir)))
        if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..")) {
            char file[1024];
            snprintf(file, sizeof file, "%s/%s", folder, entry->d_name);
            assert(!unlink(file));
        }
    closedir(dir);
    assert(!rmdir(folder));
    _exit(0);
}

int main(int argc, char **argv) {
    if (argc > 1) {
        const char *kind;
        if (argc == 5) {
            assert(!strcmp(argv[1], "10") && !strcmp(argv[2], "10") && !strcmp(argv[3], "14") &&
                   !strcmp(argv[4], "14"));
            kind = "area\n";
        } else {
            assert(argc == 2);
            cJSON *wire = cJSON_Parse(argv[1]);
            assert(wire && cJSON_GetArraySize(get(wire, "forbidden_zone_info")) == 1);
            cJSON_Delete(wire);
            kind = "zones\n";
        }
        FILE *f = fopen(getenv("GEOMETRY_TEST_LOG"), "a");
        assert(f);
        fputs(kind, f);
        assert(!fclose(f));
        return 0;
    }
    for (size_t profile_index = 0;
         profile_index < sizeof zigma_app_profiles / sizeof *zigma_app_profiles; profile_index++) {
        const char *profile = zigma_app_profiles[profile_index].name;
        for (int area = 0; area < 2; area++) {
            const char *allowed[] = {"CleanDone", "Hibernating", "Standby", "PileCharging",
                                     "DirCharging"};
            for (size_t i = 0; i < sizeof allowed / sizeof *allowed; i++)
                for (int freshness = 0; freshness < 2; freshness++)
                    check_case(argv[0], profile, allowed[i], area, "NoError", freshness, false,
                               true);
            const char *rejected[] = {"AutoClean", "PlanningRect", "Relocation",
                                      "unknown",   "FullCharge",   "ChargeDone"};
            for (size_t i = 0; i < sizeof rejected / sizeof *rejected; i++)
                check_case(argv[0], profile, rejected[i], area, "NoError", 1, false, false);
            for (int i = 0; i < 2; i++) {
                check_case(argv[0], profile, allowed[i], area, "SomeError", 0, false, false);
                check_case(argv[0], profile, allowed[i], area, "NoError", 2, false, false);
                check_case(argv[0], profile, allowed[i], area, "NoError", 3, false, false);
                check_case(argv[0], profile, allowed[i], area, "NoError", 1, true, false);
            }
            check_case(argv[0], profile, "Pause", area, "NoError", 1, false, area);
        }
    }
    puts("Geometry dispatch: all app profiles, normalized states, freshness, errors, map identity "
         "and exact dispatch PASS");
    return 0;
}

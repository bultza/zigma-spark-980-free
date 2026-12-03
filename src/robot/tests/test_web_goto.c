#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(int argc, char **argv) {
    if (argc == 4 && !strcmp(argv[1], "goto")) {
        assert(!strcmp(argv[2], "-12"));
        assert(!strcmp(argv[3], "20"));
        FILE *f = fopen(getenv("GOTO_TEST_LOG"), "a");
        assert(f);
        fputs("goto\n", f);
        fclose(f);
        return 0;
    }
    cJSON *wallmap = cJSON_Parse("{\"width\":100,\"height\":100}"),
          *line = cJSON_Parse("[{\"x\":90,\"y\":2},{\"x\":4,\"y\":80}]");
    cJSON *wall = zone_from_line(line, wallmap);
    assert(wall && !strcmp(str(wall, "kind", ""), "virtual_wall"));
    cJSON_Delete(wall);
    setnum(cJSON_GetArrayItem(line, 1), "x", 100);
    assert(!zone_from_line(line, wallmap));
    setnum(cJSON_GetArrayItem(line, 1), "x", 4.5);
    assert(!zone_from_line(line, wallmap));
    setnum(cJSON_GetArrayItem(line, 1), "x", 90);
    setnum(cJSON_GetArrayItem(line, 1), "y", 2);
    assert(!zone_from_line(line, wallmap));
    cJSON_Delete(line);
    cJSON_Delete(wallmap);
    char dir[] = "/tmp/web-goto-XXXXXX";
    assert(mkdtemp(dir));
    snprintf(data_dir, sizeof data_dir, "%s", dir);
    char map_path[512], log[512];
    snprintf(map_path, sizeof map_path, "%s/map.json", dir);
    snprintf(log, sizeof log, "%s/calls", dir);
    setenv("GOTO_TEST_LOG", log, 1);
    const char *raw = "{\"available\":true,\"map_id\":\"11\",\"width\":205,\"height\":249,\"map_"
                      "origin\":[144,59]}";
    assert(atomic_write(map_path, raw));
    map_file = map_path;
    mode = "commands";
    control_bin = argv[0];
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    cJSON *body = cJSON_Parse("{\"x\":-12,\"y\":20}");
    cJSON_AddItemToObject(body, "map_context", cJSON_Parse(raw));
    char err[256];
    assert(issue("goto", body, err, sizeof err));
    setnum(body, "x", -145);
    assert(!issue("goto", body, err, sizeof err));
    setnum(body, "x", -12.5);
    assert(!issue("goto", body, err, sizeof err));
    setnum(body, "x", -12);
    setstr(get(body, "map_context"), "map_id", "stale");
    assert(!issue("goto", body, err, sizeof err));
    setstr(get(body, "map_context"), "map_id", "11");
    assert(atomic_write(map_path, "{\"available\":false}"));
    assert(!issue("goto", body, err, sizeof err));
    assert(atomic_write(map_path, raw));
    control_bin = "/bin/false";
    assert(!issue("goto", body, err, sizeof err));
    FILE *f = fopen(log, "r");
    assert(f);
    char b[20] = {0};
    assert(fread(b, 1, sizeof b - 1, f) == 5);
    fclose(f);
    assert(!strcmp(b, "goto\n"));
    cJSON_Delete(body);
    cJSON_Delete(state);
    unlink(log);
    unlink(map_path);
    rmdir(dir);
    puts("web goto PASS: exact native arguments, stale map and invalid coordinates rejected, "
         "failures propagated, no retries");
    return 0;
}

#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "dock")) {
        FILE *f = fopen(getenv("ZIGMA_TEST_DOCK_LOG"), "a");
        assert(f);
        fputs("dock\n", f);
        fclose(f);
        struct timespec delay = {7, 0};
        nanosleep(&delay, NULL);
        return 0;
    }
    char folder[] = "/tmp/web-dock-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    char log[512];
    snprintf(log, sizeof log, "%s/calls", folder);
    setenv("ZIGMA_TEST_DOCK_LOG", log, 1);
    mode = "commands";
    control_bin = argv[0];
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    cJSON *input = cJSON_CreateObject();
    char error[200];
    double before = mw_now();
    assert(issue("dock", input, error, sizeof error));
    assert(mw_now() - before >= 7);
    FILE *f = fopen(log, "r");
    assert(f);
    char b[32] = {0};
    assert(fread(b, 1, sizeof b - 1, f) == 5);
    fclose(f);
    assert(!strcmp(b, "dock\n"));
    control_bin = "/bin/false";
    assert(!issue("dock", input, error, sizeof error));
    cJSON_Delete(input);
    cJSON_Delete(state);
    unlink(log);
    rmdir(folder);
    puts("web dock PASS: slow wake-sized dispatch completes once; failure propagates");
    return 0;
}

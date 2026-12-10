#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/mop-api-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    char helper[512], calls[512], report[512];
    snprintf(helper, sizeof helper, "%s/helper", folder);
    snprintf(calls, sizeof calls, "%s/calls", folder);
    snprintf(report, sizeof report, "%s/status", folder);
    FILE *f = fopen(helper, "w");
    assert(f);
    fprintf(f, "#!/bin/sh\nprintf '%%s %%s\\n' \"$1\" \"$2\" >> '%s'\n", calls);
    fclose(f);
    assert(!chmod(helper, 0700));
    options_bin = helper;
    status_file = report;
    mode = "commands";
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    char err[240];
    const char *invalid[] = {"{}",
                             "{\"y_mop\":1}",
                             "{\"dnd\":null}",
                             "{\"dnd\":\"true\"}",
                             "{\"y_mop\":true,\"dnd\":false}",
                             "{\"y_mop\":true,\"unknown\":false}",
                             "{\"y_mop\":true,\"y_mop\":false}"};
    for (unsigned i = 0; i < sizeof invalid / sizeof *invalid; i++) {
        cJSON *request = cJSON_Parse(invalid[i]);
        assert(!issue("setoption", request, err, sizeof err));
        cJSON_Delete(request);
    }
    assert(access(calls, F_OK));
    for (int key = 0; key < 2; key++)
        for (int value = 0; value < 2; value++) {
            cJSON *request = cJSON_CreateObject();
            cJSON_AddStringToObject(request, "action", "setoption");
            cJSON_AddBoolToObject(request, key ? "dnd" : "y_mop", value);
            assert(issue("setoption", request, err, sizeof err));
            cJSON_Delete(request);
            assert(!get(state, key ? "dnd" : "y_mop")); // Dispatch is not feedback.
        }
    char *log = read_file(calls, 1024);
    assert(log);
    assert(!strcmp(log, "y_mop false\ny_mop true\ndnd false\ndnd true\n"));
    free(log);
    cJSON *request = cJSON_Parse("{\"action\":\"dnd\",\"value\":\"false\"}");
    assert(settings_apply(request, err, sizeof err));
    cJSON_Delete(request);
    request = cJSON_Parse("{\"action\":\"y_mop\",\"value\":\"1\"}");
    assert(!settings_apply(request, err, sizeof err));
    cJSON_Delete(request);
    options_bin = NULL;
    request = cJSON_Parse("{\"dnd\":true}");
    assert(!issue("setoption", request, err, sizeof err));
    cJSON_Delete(request);
    options_bin = helper;
    const int ages[] = {0, 60, -60};
    for (unsigned i = 0; i < 3; i++) {
        cJSON *raw = cJSON_CreateObject();
        setbool(raw, "y_mop", true);
        setbool(raw, "dnd", false);
        setnum(raw, "options_read_at", time(NULL) - ages[i]);
        char *data = cJSON_PrintUnformatted(raw);
        assert(atomic_write(report, data));
        free(data);
        cJSON_Delete(raw);
        cJSON *s = status_json();
        assert(i == 0 ? cJSON_IsTrue(get(s, "y_mop")) : cJSON_IsNull(get(s, "y_mop")));
        assert(i == 0 ? cJSON_IsFalse(get(s, "dnd")) : cJSON_IsNull(get(s, "dnd")));
        cJSON_Delete(s);
        s = settings_json();
        assert(i == 0 ? cJSON_IsTrue(get(s, "y_mop")) : cJSON_IsNull(get(s, "y_mop")));
        assert(i == 0 ? cJSON_IsFalse(get(s, "dnd")) : cJSON_IsNull(get(s, "dnd")));
        cJSON_Delete(s);
    }
    unlink(report);
    cJSON *s = status_json();
    assert(cJSON_IsNull(get(s, "y_mop")));
    cJSON_Delete(s);
    mode = "demo";
    request = cJSON_Parse("{\"y_mop\":true}");
    assert(issue("setoption", request, err, sizeof err));
    cJSON_Delete(request);
    s = status_json();
    assert(cJSON_IsTrue(get(s, "y_mop")));
    cJSON_Delete(s);
    cJSON_Delete(state);
    state = NULL;
    unlink(helper);
    unlink(calls);
    char file[512];
    snprintf(file, sizeof file, "%s/state.json", folder);
    unlink(file);
    rmdir(folder);
    puts("Option API: validation, exact dispatch, no optimistic state, expiry and demo PASS");
}

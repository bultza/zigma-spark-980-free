#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/zigma-proxy-host-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    char error[200];
    cJSON *request = cJSON_CreateObject();
    setstr(request, "action", "https_proxy_host");

    assert(allowed_host("192.0.2.28:8765"));
    assert(allowed_host("192.0.2.28:9000"));
    assert(allowed_host("127.0.0.1:9000"));
    assert(allowed_host("localhost:9000"));
    assert(allowed_host("localhost"));
    assert(!allowed_host("localhost:"));
    assert(!allowed_host("localhost:0"));
    assert(!allowed_host("localhost:65536"));
    assert(!allowed_host("localhost:9000junk"));
    assert(!allowed_host("localhost:9000:443"));
    assert(!allowed_host("localhost.evil:9000"));
    assert(!allowed_host("robot.example.com"));
    for (const char **bad = (const char *[]){"*.example.com", "https://robot.example.com",
         "robot.example.com:443", "robot..example.com", "-robot.example.com",
         "robot.example.com/evil", "192.0.2.28", "ROBOT.EXAMPLE.COM", NULL}; *bad; bad++) {
        setstr(request, "value", *bad);
        assert(!settings_apply(request, error, sizeof error));
        assert(!allowed_host("robot.example.com"));
    }

    setstr(request, "value", "robot.example.com");
    assert(settings_apply(request, error, sizeof error));
    assert(allowed_host("robot.example.com"));
    assert(allowed_host("robot.example.com:443"));
    assert(!allowed_host("evil.robot.example.com"));
    assert(!allowed_host("robot.example.com.evil"));
    assert(!allowed_host("robot.example.com:8765"));
    assert(allowed_origin("robot.example.com", "https://robot.example.com"));
    assert(allowed_origin("robot.example.com:443", "https://robot.example.com"));
    assert(!allowed_origin("robot.example.com", "http://robot.example.com"));
    assert(!allowed_origin("robot.example.com", "https://evil.example.com"));
    assert(allowed_origin("192.0.2.28:8765", "http://192.0.2.28:8765"));
    assert(allowed_origin("localhost:9000", "http://localhost:9000"));
    assert(!allowed_origin("localhost:9000", "http://localhost:8765"));
    assert(!allowed_origin("192.0.2.28:8765", "https://192.0.2.28:8765"));
    cJSON *view = settings_json();
    assert(!strcmp(str(view, "https_proxy_host", ""), "robot.example.com"));
    cJSON_Delete(view);
    char saved_path[1024];
    snprintf(saved_path, sizeof saved_path, "%s/state.json", folder);
    cJSON *saved = tg_read(saved_path, 8192);
    assert(!strcmp(str(saved, "https_proxy_host", ""), "robot.example.com"));
    cJSON_Delete(saved);

    setstr(request, "value", "");
    assert(settings_apply(request, error, sizeof error));
    assert(!allowed_host("robot.example.com"));
    assert(allowed_host("192.0.2.28:8765"));
    cJSON_Delete(request);
    cJSON_Delete(state);
    return 0;
}

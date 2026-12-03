#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/experimental-test-XXXXXX";
    assert(mkdtemp(folder));
    char path[512], lock[520];
    snprintf(path, sizeof path, "%s/config.json", folder);
    snprintf(lock, sizeof lock, "%s.lock", path);
    setenv("ZIGMA_EXPERIMENTAL_FILE", path, 1);
    assert(experimental_zigma_hash(
        "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a"));
    assert(experimental_zigma_hash(
        "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c"));
    assert(!experimental_zigma_hash(
        "784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912"));
    assert(!experimental_zigma_hash(
        "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c"));
    assert(!experimental_zigma_hash("unknown"));
    for (int a = 0; a < 2; a++)
        for (int m = 0; m < 2; m++) {
            char error[200];
            cJSON *request = cJSON_CreateObject();
            setstr(request, "action", "experimental_auto_wakeup");
            setstr(request, "value", a ? "true" : "false");
            assert(settings_apply(request, error, sizeof error));
            setstr(request, "action", "experimental_manual_control");
            setstr(request, "value", m ? "true" : "false");
            assert(settings_apply(request, error, sizeof error));
            struct zigma_experiments e = experimental_read();
            assert(e.valid && e.auto_wakeup == a && e.manual_control == m);
            cJSON *view = cJSON_CreateObject();
            experimental_view(view, true);
            assert(cJSON_IsTrue(get(view, "experimental_auto_wakeup")) == a &&
                   cJSON_IsTrue(get(view, "experimental_manual_control")) == m);
            cJSON_Delete(view);
            setstr(request, "value", "yes");
            assert(!settings_apply(request, error, sizeof error));
            cJSON_Delete(request);
        }
    assert(experimental_set("auto_wakeup", true) && experimental_set("manual_control", true));
    pid_t child = fork();
    assert(child >= 0);
    if (!child)
        _exit(experimental_set("auto_wakeup", false) ? 0 : 1);
    assert(experimental_set("manual_control", false));
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
    assert(!experimental_read().auto_wakeup && !experimental_read().manual_control);
    FILE *f = fopen(path, "w");
    assert(f);
    fputs("{\"auto_wakeup\":true,\"auto_wakeup\":true}", f);
    fclose(f);
    assert(!experimental_read().valid && !experimental_read().auto_wakeup);
    assert(!experimental_set("auto_wakeup", true));
    unlink(path);
    assert(!symlink("/dev/null", path));
    assert(!experimental_read().valid && !experimental_set("auto_wakeup", true));
    unlink(path);
    unlink(lock);
    assert(!rmdir(folder));
    puts("experimental settings PASS: independent switches, persistence, concurrency, invalid file "
         "and firmware defaults");
    return 0;
}

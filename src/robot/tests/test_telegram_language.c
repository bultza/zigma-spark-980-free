#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/telegram-language-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    mode = "demo";
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");
    char error[200];
    cJSON *request = cJSON_CreateObject();
    setstr(request, "action", "language");
    for (const char **code = (const char *[]){"es", "de", "en", NULL}; *code; code++) {
        setstr(request, "value", *code);
        assert(settings_apply(request, error, sizeof error));
        assert(!strcmp(str(state, "language", ""), *code));
        char saved_path[1024];
        snprintf(saved_path, sizeof saved_path, "%s/state.json", folder);
        cJSON *saved = tg_read(saved_path, 8192);
        assert(!strcmp(str(saved, "language", ""), *code));
        cJSON_Delete(saved);
        cJSON *view = settings_json();
        assert(!strcmp(str(view, "language", ""), *code));
        cJSON_Delete(view);
        assert(strcmp(tg_phrase("Cleaning requested."), !strcmp(*code, "en")
                          ? "Cleaning requested." : !strcmp(*code, "es")
                          ? "Limpieza solicitada." : "Reinigung angefordert.") == 0);
        tg_queue = cJSON_CreateArray();
        tg_config = cJSON_CreateObject();
        assert(tg_enqueue("Cleaning requested.", 0));
        assert(!strcmp(str(cJSON_GetArrayItem(tg_queue, 0), "text", ""), tg_phrase("Cleaning requested.")));
        cJSON_Delete(tg_queue);
        cJSON_Delete(tg_config);
        tg_queue = tg_config = NULL;
    }
    setstr(request, "value", "fr");
    assert(!settings_apply(request, error, sizeof error));
    assert(!strcmp(str(state, "language", ""), "en"));
    cJSON_Delete(request);
    cJSON_Delete(state);
    char file[1024];
    snprintf(file, sizeof file, "%s/state.json", folder);
    unlink(file);
    rmdir(folder);
    puts("Telegram language PASS: persisted setting, API view, translations and invalid locale");
    return 0;
}

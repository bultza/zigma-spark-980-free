#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/telegram-language-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    snprintf(web_dir, sizeof web_dir, "%s", folder);
    for (const char **code = (const char *[]) {"en", "es", "de", "ru", "fr", NULL};
         *code; code++) {
        char path[1024];
        snprintf(path, sizeof path, "%s/lang-%s.json", folder, *code);
        FILE *language = fopen(path, "w");
        assert(language);
        assert(fputs("{}", language) >= 0);
        assert(!fclose(language));
    }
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
        setbool(tg_config, "enabled", true);
        setbool(tg_config, "errors", true);
        setbool(tg_config, "map", false);
        cJSON *status = cJSON_CreateObject();
        time_t now = time(NULL);
        setnum(status, "observed_at", now);
        setnum(status, "vendor_error_code", 0);
        setstr(status, "error", "NoError");
        tg_initialized = false;
        tg_error_announced = false;
        tg_observe(status, now);
        setnum(status, "vendor_error_code", 20);
        setstr(status, "error", "VendorError20");
        tg_observe(status, now);
        const char *notification = str(cJSON_GetArrayItem(tg_queue, 1), "text", "");
        if (!strcmp(*code, "es"))
            assert(!strcmp(notification, "Error del robot\nRobot atrapado (código 20)\nMueve el robot a una zona despejada."));
        else if (!strcmp(*code, "de"))
            assert(!strcmp(notification, "Roboterfehler\nRoboter eingeschlossen (Code 20)\nStelle den Roboter an einen frei zugänglichen Ort."));
        else
            assert(!strcmp(notification, "Robot error\nRobot is trapped (code 20)\nMove the robot to an accessible area."));
        char detail[512];
        for (size_t i = 0; i < sizeof zigma_errors / sizeof *zigma_errors; i++) {
            const struct zigma_error *entry = &zigma_errors[i];
            tg_error_text(detail, sizeof detail, entry->code, entry->name);
            if (strcmp(*code, "en")) {
                assert(strcmp(tg_phrase(entry->description), entry->description));
                assert(strcmp(tg_phrase(entry->advice), entry->advice));
            }
            assert(strstr(detail, tg_phrase(entry->description)));
            assert(strstr(detail, tg_phrase(entry->advice)));
        }
        tg_error_text(detail, sizeof detail, 99, "VendorError99");
        assert(strstr(detail, "99"));
        assert(!strstr(detail, "web"));
        cJSON_Delete(status);
        cJSON_Delete(tg_queue);
        cJSON_Delete(tg_config);
        tg_queue = tg_config = NULL;
    }
    setstr(request, "value", "ru");
    assert(settings_apply(request, error, sizeof error));
    assert(!strcmp(str(state, "language", ""), "ru"));
    cJSON *russian_view = settings_json();
    assert(!strcmp(str(russian_view, "language", ""), "ru"));
    cJSON_Delete(russian_view);
    setstr(request, "value", "fr");
    assert(settings_apply(request, error, sizeof error));
    assert(!strcmp(str(state, "language", ""), "fr"));
    setstr(request, "value", "en");
    assert(settings_apply(request, error, sizeof error));
    char french_path[1024], symlink_path[1024];
    snprintf(french_path, sizeof french_path, "%s/lang-fr.json", folder);
    assert(!unlink(french_path));
    setstr(request, "value", "fr");
    assert(!settings_apply(request, error, sizeof error));
    snprintf(symlink_path, sizeof symlink_path, "%s/lang-it.json", folder);
    assert(!symlink("lang-en.json", symlink_path));
    setstr(request, "value", "it");
    assert(!settings_apply(request, error, sizeof error));
    setstr(request, "value", "../../en");
    assert(!settings_apply(request, error, sizeof error));
    assert(!strcmp(str(state, "language", ""), "en"));
    cJSON_Delete(request);
    cJSON_Delete(state);
    char file[1024];
    snprintf(file, sizeof file, "%s/state.json", folder);
    unlink(file);
    unlink(symlink_path);
    for (const char **code = (const char *[]) {"en", "es", "de", "ru", NULL}; *code;
         code++) {
        snprintf(file, sizeof file, "%s/lang-%s.json", folder, *code);
        unlink(file);
    }
    rmdir(folder);
    puts("Telegram language PASS: persisted setting, API view, translations and invalid locale");
    return 0;
}

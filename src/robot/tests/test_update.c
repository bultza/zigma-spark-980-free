#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

static void put_text(const char *p, const char *text) {
    FILE *f = fopen(p, "wb");
    assert(f);
    fputs(text, f);
    fclose(f);
}

static void wait_update(void) {
    struct timespec pause = {0, 1000000};
    for (int i = 0; i < 5000 && update_pid; i++) {
        update_tick();
        if (update_pid)
            nanosleep(&pause, NULL);
    }
    assert(!update_pid);
}

static void fake_response(const char *json) {
    assert(!setenv("ZIGMA_TEST_RESPONSE", json, 1));
}

int main(void) {
    char folder[] = "/tmp/zigma-update-XXXXXX";
    assert(mkdtemp(folder));
    snprintf(data_dir, sizeof data_dir, "%s", folder);
    state = cJSON_CreateObject();
    cJSON_AddArrayToObject(state, "events");

    char version_file[512], response_file[512], config_file[512];
    snprintf(version_file, sizeof version_file, "%s/installer-version.txt", folder);
    snprintf(response_file, sizeof response_file, "%s/update-check.response.json", folder);
    snprintf(config_file, sizeof config_file, "%s/curl-config.txt", folder);
    put_text(version_file, "v1.1-rc51\n");
    installer_version_file = version_file;

    assert(update_version_newer("v1.1-rc54", "v1.1-rc51"));
    assert(!update_version_newer("v1.1-rc54", "v1.1-rc54"));
    assert(!update_version_newer("v1.1-rc51", "v1.1-rc54"));
    assert(update_version_newer("v1.1-rc10", "v1.1-rc9"));
    assert(update_version_newer("v1.2-rc1", "v1.1-rc54"));
    assert(update_version_newer("1.1.1", "1.1"));
    assert(!update_version_newer("1.1", "1.1.0"));
    assert(!update_version_newer("not-a-version", "v1.1-rc51"));
    assert(!update_version_newer("v1.1-rc54", ""));
    assert(update_tag_valid("v1.1-rc54"));
    assert(!update_tag_valid(""));
    assert(!update_tag_valid("v1.1/../x"));
    assert(update_release_url_valid(
        "https://github.com/bultza/zigma-spark-980-free/releases/tag/v1.1-rc54"));
    assert(!update_release_url_valid("https://example.com/releases/tag/v1.1-rc54"));
    assert(!update_release_url_valid(
        "https://github.com/bultza/zigma-spark-980-free/releases/../evil"));
    assert(update_cache_is_stale(2000, 0, false));
    assert(!update_cache_is_stale(2000, 1000, true));
    assert(update_cache_is_stale(2000 + UPDATE_CHECK_INTERVAL, 2000, true));
    assert(!update_cache_is_stale(2000 + UPDATE_CHECK_INTERVAL - 1, 2000, true));
    assert(update_cache_is_stale(2000 + UPDATE_CHECK_RETRY, 2000, false));
    assert(!update_cache_is_stale(2000 + UPDATE_CHECK_RETRY - 1, 2000, false));
    assert(update_cache_is_stale(3000, 3400, true));

    /* No transport: the view reports it and manual checks do not start a child. */
    cJSON *view = update_view();
    assert(cJSON_IsTrue(get(view, "enabled")));
    assert(!cJSON_IsTrue(get(view, "available")));
    assert(!cJSON_IsTrue(get(view, "checking")));
    assert(!strcmp(str(view, "installed_version", ""), "v1.1-rc51"));
    assert(cJSON_IsNull(get(view, "latest_version")));
    assert(cJSON_IsNull(get(view, "release_url")));
    assert(!cJSON_IsTrue(get(view, "update_available")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    assert(!strcmp(str(view, "error", ""), "unavailable"));
    cJSON_Delete(view);
    view = update_manual_check();
    assert(!cJSON_IsTrue(get(view, "checking")));
    assert(!strcmp(str(view, "error", ""), "unavailable"));
    cJSON_Delete(view);
    update_tick();
    assert(!update_pid);

    /* A fake curl receives the private config on stdin and writes the response file. */
    char curl[512];
    snprintf(curl, sizeof curl, "%s/fake-curl", folder);
    put_text(curl,
             "#!/bin/sh\n"
             "cat > \"$ZIGMA_TEST_CURL_CONFIG\" || exit 90\n"
             "printf '%s' \"$ZIGMA_TEST_RESPONSE\" > \"$ZIGMA_TEST_OUTPUT\"\n"
             "exit \"${ZIGMA_TEST_CURL_EXIT:-0}\"\n");
    assert(!chmod(curl, 0700));
    assert(!setenv("ZIGMA_TEST_CURL_CONFIG", config_file, 1));
    assert(!setenv("ZIGMA_TEST_OUTPUT", response_file, 1));
    assert(!setenv("ZIGMA_TEST_CURL_EXIT", "0", 1));
    /* The CA path is only interpolated into the curl config. */
    telegram_ca = version_file;
    telegram_curl = curl;
    update_backoff_until = 0;

    view = update_view();
    assert(cJSON_IsTrue(get(view, "available")));
    assert(!strcmp(str(view, "error", ""), ""));
    cJSON_Delete(view);

    /* The first enabled tick starts the background check; its result is cached. */
    fake_response("{\"tag_name\":\"v1.1-rc54\",\"html_url\":"
                  "\"https://github.com/bultza/zigma-spark-980-free/releases/tag/v1.1-rc54\","
                  "\"draft\":false,\"prerelease\":false}");
    update_tick();
    assert(update_pid != 0);
    view = update_manual_check(); /* Joining a running check marks the result manual. */
    assert(cJSON_IsTrue(get(view, "checking")));
    cJSON_Delete(view);
    wait_update();
    char config[2048];
    FILE *cf = fopen(config_file, "rb");
    assert(cf);
    size_t config_len = fread(config, 1, sizeof config - 1, cf);
    fclose(cf);
    config[config_len] = 0;
    assert(strstr(config, "url = \"https://api.github.com/repos/bultza/zigma-spark-980-free/"
                          "releases/latest\""));
    assert(strstr(config, "proto = \"=https\""));
    assert(strstr(config, "max-filesize = 131072"));
    assert(strstr(config, "Accept: application/vnd.github+json"));
    assert(access(response_file, F_OK));

    view = update_view();
    assert(cJSON_IsTrue(get(view, "enabled")));
    assert(!cJSON_IsTrue(get(view, "checking")));
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    assert(!strcmp(str(view, "release_url", ""),
                   "https://github.com/bultza/zigma-spark-980-free/releases/tag/v1.1-rc54"));
    assert(cJSON_IsTrue(get(view, "update_available")));
    assert(cJSON_IsTrue(get(view, "notice")));
    assert(cJSON_IsTrue(get(view, "manual")));
    double checked = num(view, "last_checked", 0);
    assert(checked > 0);
    assert(!strcmp(str(view, "error", ""), ""));
    cJSON_Delete(view);
    cJSON *cache = update_cache_read();
    assert(cache && cJSON_IsTrue(get(cache, "ok")));
    cJSON_Delete(cache);

    /* A fresh successful cache suppresses automatic checks. */
    fake_response("{\"tag_name\":\"v9.9-rc1\",\"html_url\":"
                  "\"https://github.com/bultza/zigma-spark-980-free/releases/tag/v9.9-rc1\"}");
    update_tick();
    assert(!update_pid);
    view = update_view();
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    cJSON_Delete(view);

    /* Disabling stops automatic checks, hides the notice, persists and rejects bad values. */
    char error[200] = {0};
    cJSON *request = cJSON_CreateObject();
    setstr(request, "action", "update_check");
    setstr(request, "value", "no");
    assert(!settings_apply(request, error, sizeof error));
    assert(*error);
    assert(update_enabled());
    setstr(request, "value", "false");
    assert(settings_apply(request, error, sizeof error));
    assert(!update_enabled());
    view = update_view();
    assert(!cJSON_IsTrue(get(view, "enabled")));
    assert(cJSON_IsTrue(get(view, "update_available")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    assert(!cJSON_IsTrue(get(view, "manual")));
    cJSON_Delete(view);
    char state_file[512];
    snprintf(state_file, sizeof state_file, "%s/state.json", folder);
    char *saved = read_file(state_file, 65536);
    assert(saved && strstr(saved, "\"update_check\":false"));
    free(saved);

    fake_response("{\"tag_name\":\"v1.1-rc54\",\"html_url\":"
                  "\"https://github.com/bultza/zigma-spark-980-free/releases/tag/v1.1-rc54\","
                  "\"draft\":false,\"prerelease\":false}");
    update_tick();
    assert(!update_pid);
    view = update_manual_check();
    assert(cJSON_IsTrue(get(view, "checking")));
    cJSON_Delete(view);
    wait_update();
    view = update_view();
    assert(!cJSON_IsTrue(get(view, "enabled")));
    assert(cJSON_IsTrue(get(view, "manual")));
    assert(cJSON_IsTrue(get(view, "update_available")));
    assert(cJSON_IsTrue(get(view, "notice")));
    cJSON_Delete(view);

    /* Saving the disabled setting again clears the manual notice but keeps the release. */
    setstr(request, "value", "false");
    assert(settings_apply(request, error, sizeof error));
    view = update_view();
    assert(!cJSON_IsTrue(get(view, "manual")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    assert(cJSON_IsTrue(get(view, "update_available")));
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    cJSON_Delete(view);

    /* Saving disabled during a manual request must also clear its pending notice. */
    view = update_manual_check();
    assert(cJSON_IsTrue(get(view, "checking")));
    cJSON_Delete(view);
    assert(settings_apply(request, error, sizeof error));
    wait_update();
    view = update_view();
    assert(!cJSON_IsTrue(get(view, "enabled")));
    assert(!cJSON_IsTrue(get(view, "manual")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    assert(cJSON_IsTrue(get(view, "update_available")));
    cJSON_Delete(view);

    /* Re-enabling shows the cached notice again without another request. */
    setstr(request, "value", "true");
    assert(settings_apply(request, error, sizeof error));
    assert(update_enabled());
    view = update_view();
    assert(cJSON_IsTrue(get(view, "enabled")));
    assert(cJSON_IsTrue(get(view, "notice")));
    cJSON_Delete(view);
    saved = read_file(state_file, 65536);
    assert(saved && strstr(saved, "\"update_check\":true"));
    free(saved);
    cJSON_Delete(request);

    /* A network failure records its error but keeps the last known release. */
    cache = update_cache_read();
    double success_at = (double)time(NULL) - 3600;
    setnum(cache, "last_success", success_at);
    assert(update_cache_write(cache));
    cJSON_Delete(cache);
    assert(!setenv("ZIGMA_TEST_CURL_EXIT", "22", 1));
    view = update_manual_check();
    cJSON_Delete(view);
    wait_update();
    view = update_view();
    assert(!strcmp(str(view, "error", ""), "network"));
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    assert(cJSON_IsTrue(get(view, "update_available")));
    assert(cJSON_IsTrue(get(view, "notice")));
    double failed_at = num(view, "last_checked", 0);
    assert(failed_at >= checked);
    assert(num(view, "last_success", 0) == success_at);
    assert(failed_at > success_at);
    cJSON_Delete(view);
    assert(access(response_file, F_OK));

    /* Failed checks wait for the short retry interval, not the full day. */
    assert(!setenv("ZIGMA_TEST_CURL_EXIT", "0", 1));
    fake_response("not json");
    update_tick();
    assert(!update_pid);
    cache = update_cache_read();
    assert(cache);
    setnum(cache, "checked_at", (double)time(NULL) - UPDATE_CHECK_RETRY - 1);
    assert(update_cache_write(cache));
    cJSON_Delete(cache);
    update_tick();
    assert(update_pid != 0);
    wait_update();
    view = update_view();
    assert(!strcmp(str(view, "error", ""), "invalid_response"));
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    cJSON_Delete(view);

    /* Drafts, prereleases and foreign URLs are never trusted as notices. */
    fake_response("{\"tag_name\":\"v9.9-rc1\",\"draft\":false,\"prerelease\":true}");
    view = update_manual_check();
    cJSON_Delete(view);
    wait_update();
    view = update_view();
    assert(!strcmp(str(view, "error", ""), "invalid_response"));
    assert(!strcmp(str(view, "latest_version", ""), "v1.1-rc54"));
    cJSON_Delete(view);
    fake_response("{\"tag_name\":\"v1.2-rc1\",\"html_url\":\"https://example.com/evil\","
                  "\"draft\":false,\"prerelease\":false}");
    view = update_manual_check();
    cJSON_Delete(view);
    wait_update();
    view = update_view();
    assert(!strcmp(str(view, "error", ""), ""));
    assert(!strcmp(str(view, "latest_version", ""), "v1.2-rc1"));
    assert(!strcmp(str(view, "release_url", ""), UPDATE_RELEASE_LATEST));
    assert(cJSON_IsTrue(get(view, "update_available")));
    cJSON_Delete(view);

    /* An unreadable installed version never claims an update or a notice. */
    installer_version_file = "/nonexistent/installer-version.txt";
    view = update_view();
    assert(cJSON_IsNull(get(view, "installed_version")));
    assert(!cJSON_IsTrue(get(view, "update_available")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    assert(!strcmp(str(view, "latest_version", ""), "v1.2-rc1"));
    cJSON_Delete(view);
    installer_version_file = version_file;

    /* An already installed latest version is up to date without a notice. */
    put_text(version_file, "v1.2-rc1\n");
    view = update_view();
    assert(!cJSON_IsTrue(get(view, "update_available")));
    assert(!cJSON_IsTrue(get(view, "notice")));
    cJSON_Delete(view);
    put_text(version_file, "v1.1-rc51\n");

    /* Manual check when the transport is unavailable returns the view unchanged. */
    telegram_curl = NULL;
    view = update_manual_check();
    assert(!cJSON_IsTrue(get(view, "checking")));
    assert(!strcmp(str(view, "error", ""), "unavailable"));
    cJSON_Delete(view);
    telegram_curl = curl;

    update_stop();
    cJSON_Delete(state);
    state = NULL;
    puts("update check PASS: version order, 24h cache, retry, persistence, manual notice, "
         "transport errors and untrusted responses");
    return 0;
}

#ifndef ZIGMA_UPDATE_H
#define ZIGMA_UPDATE_H
/* Firmware update notice: bounded background HTTPS check, cached for one day.
 * Only the public GitHub Releases API is queried; nothing is downloaded or installed. */
#define UPDATE_CHECK_INTERVAL (24 * 60 * 60)
#define UPDATE_CHECK_RETRY (15 * 60)
#define UPDATE_CHECK_TIMEOUT 20
#define UPDATE_CHECK_MAX_BODY 131072
#define UPDATE_RELEASE_BASE "https://github.com/bultza/zigma-spark-980-free/releases/"
#define UPDATE_RELEASE_LATEST UPDATE_RELEASE_BASE "latest"
#define UPDATE_RELEASES_API "https://api.github.com/repos/bultza/zigma-spark-980-free/releases/latest"

static pid_t update_pid;
static time_t update_started, update_backoff_until;
static bool update_active_manual;

typedef struct {
    unsigned long major, minor, patch;
    bool prerelease;
    char pre[32];
} update_version;

static bool update_number(const char **text, unsigned long *value) {
    const char *p = *text;
    if (!isdigit((unsigned char)*p))
        return false;
    unsigned long n = 0;
    int digits = 0;
    while (isdigit((unsigned char)*p)) {
        if (digits++ >= 6)
            return false;
        n = n * 10 + (unsigned long)(*p - '0');
        p++;
    }
    *value = n;
    *text = p;
    return true;
}

static bool update_version_parse(const char *text, update_version *v) {
    memset(v, 0, sizeof *v);
    if (!text)
        return false;
    const char *p = text;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p == 'v' || *p == 'V')
        p++;
    if (!update_number(&p, &v->major) || *p != '.')
        return false;
    p++;
    if (!update_number(&p, &v->minor))
        return false;
    if (*p == '.') {
        p++;
        if (!update_number(&p, &v->patch))
            return false;
    }
    if (*p == '+') {
        p++;
        if (!*p)
            return false;
        for (; *p; p++)
            if (!isalnum((unsigned char)*p) && *p != '.' && *p != '-')
                return false;
        return true;
    }
    if (*p == '-') {
        p++;
        if (!*p)
            return false;
        v->prerelease = true;
        size_t n = 0;
        for (; *p; p++) {
            if (!isalnum((unsigned char)*p) && *p != '.' && *p != '-' && *p != '_')
                return false;
            if (n + 1 >= sizeof v->pre)
                return false;
            v->pre[n++] = (char)tolower((unsigned char)*p);
        }
        v->pre[n] = 0;
        return true;
    }
    return !*p;
}

static bool update_pre_token(const char **text, char *out, size_t cap) {
    const char *p = *text;
    while (*p == '.' || *p == '-' || *p == '_')
        p++;
    if (!*p) {
        *text = p;
        return false;
    }
    const char *start = p;
    while (*p && *p != '.' && *p != '-' && *p != '_')
        p++;
    size_t n = (size_t)(p - start);
    if (n >= cap)
        n = cap - 1;
    memcpy(out, start, n);
    out[n] = 0;
    *text = p;
    return true;
}

static int update_pre_token_order(const char *a, const char *b) {
    while (*a && *b) {
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b)) {
            unsigned long x = 0, y = 0;
            while (isdigit((unsigned char)*a)) {
                if (x < 100000000UL)
                    x = x * 10 + (unsigned long)(*a - '0');
                a++;
            }
            while (isdigit((unsigned char)*b)) {
                if (y < 100000000UL)
                    y = y * 10 + (unsigned long)(*b - '0');
                b++;
            }
            if (x != y)
                return x < y ? -1 : 1;
        } else {
            if (*a != *b)
                return (unsigned char)*a < (unsigned char)*b ? -1 : 1;
            a++;
            b++;
        }
    }
    if (*a)
        return 1;
    if (*b)
        return -1;
    return 0;
}

static int update_pre_order(const char *a, const char *b) {
    char x[40], y[40];
    while (true) {
        const char *pa = a, *pb = b;
        bool ha = update_pre_token(&pa, x, sizeof x), hb = update_pre_token(&pb, y, sizeof y);
        a = pa;
        b = pb;
        if (!ha || !hb)
            return ha ? 1 : hb ? -1 : 0;
        int order = update_pre_token_order(x, y);
        if (order)
            return order;
    }
}

static int update_version_order(const update_version *a, const update_version *b) {
    if (a->major != b->major)
        return a->major < b->major ? -1 : 1;
    if (a->minor != b->minor)
        return a->minor < b->minor ? -1 : 1;
    if (a->patch != b->patch)
        return a->patch < b->patch ? -1 : 1;
    if (a->prerelease != b->prerelease)
        return a->prerelease ? -1 : 1;
    return a->prerelease ? update_pre_order(a->pre, b->pre) : 0;
}

static bool update_version_newer(const char *latest, const char *installed) {
    update_version a, b;
    if (!update_version_parse(latest, &a) || !update_version_parse(installed, &b))
        return false;
    return update_version_order(&a, &b) > 0;
}

static bool update_enabled(void) {
    cJSON *value = state ? get(state, "update_check") : NULL;
    if (cJSON_IsBool(value))
        return cJSON_IsTrue(value);
    if (cJSON_IsString(value))
        return strcmp(value->valuestring, "false") != 0;
    return true;
}

static void update_cache_path(char *out, size_t n) {
    path(out, n, "update-check.json");
}

static cJSON *update_cache_read(void) {
    char p[1024];
    update_cache_path(p, sizeof p);
    char *raw = read_file(p, 8192);
    cJSON *cache = raw ? strict_json(raw) : NULL;
    free(raw);
    if (!cJSON_IsObject(cache) || !cJSON_IsNumber(get(cache, "checked_at")) ||
        get(cache, "checked_at")->valuedouble <= 0) {
        cJSON_Delete(cache);
        return NULL;
    }
    return cache;
}

static bool update_cache_write(cJSON *cache) {
    char p[1024];
    update_cache_path(p, sizeof p);
    char *raw = cJSON_PrintUnformatted(cache);
    bool ok = raw && atomic_write(p, raw);
    free(raw);
    return ok;
}

static bool update_cache_is_stale(time_t now, double checked, bool ok) {
    if (checked <= 0 || checked > (double)now + 300)
        return true;
    return (double)now - checked >= (ok ? UPDATE_CHECK_INTERVAL : UPDATE_CHECK_RETRY);
}

static const char *update_error_code(const char *code) {
    return !strcmp(code, "network") || !strcmp(code, "invalid_response") ||
                   !strcmp(code, "unavailable") || !strcmp(code, "start_failed")
               ? code
               : "network";
}

static bool update_installed_version(char *out, size_t n) {
    cJSON *about = cJSON_CreateObject();
    installer_version_view(about);
    const char *version = str(about, "installer_version", "");
    bool found = *version && strlen(version) < n;
    if (found)
        snprintf(out, n, "%s", version);
    cJSON_Delete(about);
    return found;
}

static bool update_release_url_valid(const char *url) {
    size_t base = strlen(UPDATE_RELEASE_BASE);
    if (!url || strncmp(url, UPDATE_RELEASE_BASE, base))
        return false;
    const char *rest = url + base;
    if (strncmp(rest, "tag/", 4))
        return false;
    rest += 4;
    size_t n = strlen(rest);
    if (n < 1 || n > 64)
        return false;
    for (const char *p = rest; *p; p++)
        if (!isalnum((unsigned char)*p) && !strchr("._+-", *p))
            return false;
    return true;
}

static bool update_tag_valid(const char *tag) {
    size_t n = tag ? strlen(tag) : 0;
    if (n < 1 || n > 64)
        return false;
    for (const char *p = tag; *p; p++)
        if (!isalnum((unsigned char)*p) && !strchr("._+-", *p))
            return false;
    return true;
}

static cJSON *update_view(void) {
    cJSON *out = cJSON_CreateObject();
    bool enabled = update_enabled(), available = telegram_curl && telegram_ca;
    setbool(out, "enabled", enabled);
    setbool(out, "available", available);
    setbool(out, "checking", update_pid != 0);
    char installed[257] = {0};
    bool has_installed = update_installed_version(installed, sizeof installed);
    if (has_installed)
        setstr(out, "installed_version", installed);
    else
        cJSON_AddNullToObject(out, "installed_version");
    cJSON *cache = update_cache_read();
    double checked = cache ? num(cache, "checked_at", 0) : 0;
    bool manual = cache && cJSON_IsTrue(get(cache, "manual"));
    const char *tag = cache ? str(cache, "tag_name", "") : "";
    const char *url = cache ? str(cache, "release_url", "") : "";
    bool has_tag = update_tag_valid(tag);
    bool update = has_tag && has_installed && update_version_newer(tag, installed);
    setnum(out, "last_checked", checked > 0 ? checked : 0);
    setnum(out, "last_success", cache ? num(cache, "last_success", 0) : 0);
    setbool(out, "manual", manual);
    if (has_tag) {
        setstr(out, "latest_version", tag);
        setstr(out, "release_url",
               update_release_url_valid(url) ? url : UPDATE_RELEASE_LATEST);
    } else {
        cJSON_AddNullToObject(out, "latest_version");
        cJSON_AddNullToObject(out, "release_url");
    }
    setbool(out, "update_available", update);
    setbool(out, "notice", update && (enabled || manual));
    const char *error = "";
    if (!available)
        error = "unavailable";
    else if (cache && !cJSON_IsTrue(get(cache, "ok")))
        error = update_error_code(str(cache, "error", ""));
    setstr(out, "error", error);
    cJSON_Delete(cache);
    return out;
}

static bool update_start(bool manual) {
    if (update_pid || !telegram_curl || !telegram_ca)
        return false;
    char out[1024];
    path(out, sizeof out, "update-check.response.json");
    unlink(out);
    char config[2048];
    int len = snprintf(config, sizeof config,
                       "url = \"%s\"\ncacert = \"%s\"\noutput = \"%s\"\nsilent\n"
                       "connect-timeout = 8\nmax-time = 15\nmax-filesize = %d\n"
                       "proto = \"=https\"\nproxy = \"\"\n"
                       "header = \"Accept: application/vnd.github+json\"\n"
                       "header = \"User-Agent: Zigma-Free-Update-Check\"\n"
                       "header = \"X-GitHub-Api-Version: 2022-11-28\"\n",
                       UPDATE_RELEASES_API, telegram_ca, out, UPDATE_CHECK_MAX_BODY);
    if (len < 0 || len >= (int)sizeof config)
        return false;
    int pipes[2];
    if (pipe(pipes))
        return false;
    pid_t parent = getpid();
    pid_t child = fork();
    if (child < 0) {
        close(pipes[0]);
        close(pipes[1]);
        return false;
    }
    if (!child) {
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent)
            _exit(126);
        dup2(pipes[0], STDIN_FILENO);
        close(pipes[0]);
        close(pipes[1]);
        int null = open("/dev/null", O_WRONLY);
        if (null >= 0) {
            dup2(null, STDOUT_FILENO);
            dup2(null, STDERR_FILENO);
            if (null > 2)
                close(null);
        }
        if (listener >= 0)
            close(listener);
        execl(telegram_curl, telegram_curl, "-q", "--config", "-", (char *)NULL);
        _exit(127);
    }
    close(pipes[0]);
    size_t at = 0;
    while (at < (size_t)len) {
        ssize_t n = write(pipes[1], config + at, (size_t)len - at);
        if (n <= 0)
            break;
        at += (size_t)n;
    }
    close(pipes[1]);
    update_pid = child;
    update_started = time(NULL);
    update_active_manual = manual;
    return true;
}

static void update_finish(int rc) {
    char out[1024];
    path(out, sizeof out, "update-check.response.json");
    char *raw = rc == 0 ? read_file(out, UPDATE_CHECK_MAX_BODY) : NULL;
    unlink(out);
    cJSON *result = update_cache_read();
    if (!result)
        result = cJSON_CreateObject();
    setnum(result, "checked_at", (double)time(NULL));
    bool ok = false;
    char tag[65] = {0}, url[256] = {0};
    const char *error = "network";
    cJSON *body = raw ? strict_json(raw) : NULL;
    free(raw);
    if (rc == 0) {
        if (cJSON_IsObject(body)) {
            const char *value = str(body, "tag_name", ""), *link = str(body, "html_url", "");
            if (!cJSON_IsTrue(get(body, "draft")) && !cJSON_IsTrue(get(body, "prerelease")) &&
                update_tag_valid(value)) {
                ok = true;
                snprintf(tag, sizeof tag, "%s", value);
                snprintf(url, sizeof url, "%s",
                         update_release_url_valid(link) ? link : UPDATE_RELEASE_LATEST);
            } else
                error = "invalid_response";
        } else
            error = "invalid_response";
    }
    cJSON_Delete(body);
    if (ok) {
        cJSON_DeleteItemFromObjectCaseSensitive(result, "error");
        setbool(result, "ok", true);
        setnum(result, "last_success", (double)time(NULL));
        setstr(result, "tag_name", tag);
        setstr(result, "release_url", url);
        /* The result belongs to the check that produced it. A manual one-time
         * check keeps its notice until this setting is saved again. */
        setbool(result, "manual", update_active_manual);
    } else {
        setbool(result, "ok", false);
        setstr(result, "error", error);
        /* Keep the last known release so a temporary network failure does not hide it. */
    }
    update_cache_write(result);
    cJSON_Delete(result);
    update_active_manual = false;
}

static void update_tick(void) {
    time_t now = time(NULL);
    if (update_pid) {
        int status = 0;
        pid_t done = waitpid(update_pid, &status, WNOHANG);
        if (!done && now - update_started > UPDATE_CHECK_TIMEOUT) {
            kill(update_pid, SIGKILL);
            waitpid(update_pid, &status, 0);
            update_pid = 0;
            update_finish(1);
            return;
        }
        if (done == update_pid) {
            int rc = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
            update_pid = 0;
            update_finish(rc);
        } else if (done < 0 && errno != EINTR) {
            update_pid = 0;
            update_finish(1);
        }
    }
    if (!update_enabled() || update_pid || !telegram_curl || !telegram_ca ||
        now < update_backoff_until)
        return;
    cJSON *cache = update_cache_read();
    double checked = cache ? num(cache, "checked_at", 0) : 0;
    bool ok = cache && cJSON_IsTrue(get(cache, "ok"));
    cJSON_Delete(cache);
    if (!update_cache_is_stale(now, checked, ok))
        return;
    if (!update_start(false))
        update_backoff_until = now + 300;
}

static cJSON *update_manual_check(void) {
    if (!telegram_curl || !telegram_ca)
        return update_view();
    if (!update_pid) {
        if (!update_start(true)) {
            cJSON *view = update_view();
            setstr(view, "error", "start_failed");
            return view;
        }
    } else
        update_active_manual = true;
    return update_view();
}

static void update_stop(void) {
    if (update_pid) {
        kill(update_pid, SIGKILL);
        waitpid(update_pid, NULL, 0);
        update_pid = 0;
    }
    char out[1024];
    path(out, sizeof out, "update-check.response.json");
    unlink(out);
}
#endif

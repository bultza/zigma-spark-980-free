#ifndef ZIGMA_RELEASE_H
#define ZIGMA_RELEASE_H
/* Installed artifact metadata is trusted only when the bytes match the release. */
static const char *release_file = "/root/zigma-free/release.json";
/* Display-only label: no digest, expected value, status or integrity decision. */
static const char *installer_version_file = "/root/zigma-free/installer-version.txt";
static const char *factory_version_file = "/root/app_server/version";

static void installer_version_view(cJSON *out) {
    char text[257];
    ssize_t n = -1;
    int fd = open(installer_version_file, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd >= 0) {
        struct stat st;
        if (!fstat(fd, &st) && S_ISREG(st.st_mode))
            n = read(fd, text, sizeof(text) - 1);
        close(fd);
    }
    if (n > 0) {
        text[n] = 0;
        while (n > 0 && (text[n - 1] == '\n' || text[n - 1] == '\r'))
            text[--n] = 0;
    }
    if (n > 0)
        cJSON_AddStringToObject(out, "installer_version", text);
    else
        cJSON_AddNullToObject(out, "installer_version");
}

/* Informational vendor metadata. app.afw is a recorded value, not an MCU probe. */
static void factory_version_view(cJSON *out) {
    cJSON_AddNullToObject(out, "app_server_version");
    cJSON_AddNullToObject(out, "app_afw_version");
    char text[1024];
    int fd = open(factory_version_file, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return;
    struct stat st;
    ssize_t n = -1;
    if (!fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size < (off_t)sizeof(text))
        n = read(fd, text, sizeof(text) - 1);
    close(fd);
    if (n <= 0)
        return;
    text[n] = 0;
    char *save = NULL;
    for (char *line = strtok_r(text, "\n", &save); line; line = strtok_r(NULL, "\n", &save)) {
        const char *key = NULL;
        char *value = strchr(line, ':');
        if (!value)
            continue;
        *value++ = 0;
        if (!strcmp(line, "app_server")) key = "app_server_version";
        else if (!strcmp(line, "app.afw")) key = "app_afw_version";
        if (!key)
            continue;
        while (*value == ' ' || *value == '\t') value++;
        size_t length = strlen(value);
        while (length && (value[length - 1] == '\r' || value[length - 1] == ' ' || value[length - 1] == '\t'))
            value[--length] = 0;
        if (!length || length > 80)
            continue;
        bool printable = true;
        for (size_t i = 0; i < length; i++)
            if ((unsigned char)value[i] < 32 || (unsigned char)value[i] > 126)
                printable = false;
        if (printable) {
            cJSON_DeleteItemFromObjectCaseSensitive(out, key);
            cJSON_AddStringToObject(out, key, value);
        }
    }
}

static bool release_digest(const char *file, char hex[65]) {
    int fd = open(file, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0)
        return false;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_size > 20 * 1024 * 1024) {
        close(fd);
        return false;
    }
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    int rc = mbedtls_sha256_starts(&ctx, 0);
    unsigned char buf[16384], hash[32];
    ssize_t n = 0;
    while (!rc && (n = read(fd, buf, sizeof buf)) > 0)
        rc = mbedtls_sha256_update(&ctx, buf, (size_t)n);
    if (n < 0)
        rc = 1;
    if (!rc)
        rc = mbedtls_sha256_finish(&ctx, hash);
    mbedtls_sha256_free(&ctx);
    close(fd);
    if (rc)
        return false;
    for (unsigned i = 0; i < 32; i++)
        snprintf(hex + 2 * i, 3, "%02x", hash[i]);
    return true;
}

static cJSON *release_view(void) {
    cJSON *out = cJSON_CreateObject(), *items = cJSON_AddArrayToObject(out, "items");
    installer_version_view(out);
    factory_version_view(out);
    char *raw = read_file(release_file, 65536);
    cJSON *manifest = raw ? strict_json(raw) : NULL;
    free(raw);
    cJSON *list = get(manifest, "items");
    bool available = cJSON_IsArray(list) && cJSON_GetArraySize(list) <= 64;
    setbool(out, "available", available);
    if (available) {
        cJSON *entry;
        cJSON_ArrayForEach(entry, list) {
            const char *file = str(entry, "path", "");
            if (!safe_path(file))
                continue;
            cJSON *item = cJSON_Duplicate(entry, 1);
            char actual[65];
            bool present = release_digest(file, actual);
            bool matches = present && !strcmp(actual, str(entry, "sha256", ""));
            setstr(item, "status", matches ? "verified" : present ? "modified" : "missing");
            if (!matches) {
                cJSON_DeleteItemFromObjectCaseSensitive(item, "version");
                cJSON_AddNullToObject(item, "version");
                cJSON_DeleteItemFromObjectCaseSensitive(item, "compiled_at");
                cJSON_AddNullToObject(item, "compiled_at");
                cJSON_DeleteItemFromObjectCaseSensitive(item, "prepared_at");
            }
            cJSON_AddItemToArray(items, item);
        }
    }
    cJSON_Delete(manifest);
    return out;
}
#endif

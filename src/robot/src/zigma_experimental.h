#ifndef ZIGMA_EXPERIMENTAL_H
#define ZIGMA_EXPERIMENTAL_H
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/file.h>
#include "cJSON.h"
#include "mbedtls/sha256.h"

struct zigma_experiments {
    bool auto_wakeup, manual_control, valid;
};

static inline const char *experimental_path(void) {
    const char *p = getenv("ZIGMA_EXPERIMENTAL_FILE");
    return p && *p ? p : "/root/etc/zigma-experiments.json";
}

/* Reviewed native Zigma app hashes, not the cosmetic brand fallback. */
static inline bool experimental_zigma_hash(const char *hash) {
    return !strcmp(hash, "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a") ||
           !strcmp(hash, "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c") ||
           !strcmp(hash, "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc");
}

static inline bool experimental_default(void) {
    FILE *f = fopen("/root/app_server/wifi_app_server_grit", "rb");
    if (!f)
        return false;
    mbedtls_sha256_context c;
    mbedtls_sha256_init(&c);
    int rc = mbedtls_sha256_starts(&c, 0);
    unsigned char b[16384], digest[32];
    size_t n;
    while (!rc && (n = fread(b, 1, sizeof b, f)) > 0)
        rc = mbedtls_sha256_update(&c, b, n);
    if (ferror(f))
        rc = -1;
    fclose(f);
    if (!rc)
        rc = mbedtls_sha256_finish(&c, digest);
    mbedtls_sha256_free(&c);
    if (rc)
        return false;
    char hex[65];
    for (unsigned i = 0; i < 32; i++)
        snprintf(hex + 2 * i, 3, "%02x", digest[i]);
    return experimental_zigma_hash(hex);
}

static inline struct zigma_experiments experimental_read(void) {
    struct zigma_experiments e = {0};
    int fd = open(experimental_path(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0) {
        if (errno == ENOENT) {
            e.auto_wakeup = e.manual_control = experimental_default();
            e.valid = true;
        }
        return e;
    }
    struct stat st;
    char b[513];
    ssize_t n = -1;
    if (!fstat(fd, &st) && S_ISREG(st.st_mode) && st.st_size > 0 && st.st_size < 513)
        n = read(fd, b, sizeof b - 1);
    close(fd);
    if (n <= 0 || n != st.st_size)
        return e;
    b[n] = 0;
    cJSON *j = cJSON_ParseWithLengthOpts(b, (size_t)n + 1, NULL, 1);
    if (cJSON_IsObject(j) && cJSON_GetArraySize(j) == 2) {
        cJSON *a = cJSON_GetObjectItemCaseSensitive(j, "auto_wakeup"),
              *m = cJSON_GetObjectItemCaseSensitive(j, "manual_control");
        if (cJSON_IsBool(a) && cJSON_IsBool(m)) {
            e.auto_wakeup = cJSON_IsTrue(a);
            e.manual_control = cJSON_IsTrue(m);
            e.valid = true;
        }
    }
    cJSON_Delete(j);
    return e;
}

/* Only root's local settings API writes this file. Lock/read/atomic replace
 * preserves the other switch and existing choices across upgrades. */
static inline bool experimental_set(const char *key, bool value) {
    if (strcmp(key, "auto_wakeup") && strcmp(key, "manual_control"))
        return false;
    char lockpath[1024], tmp[1024];
    const char *path = experimental_path();
    if (snprintf(lockpath, sizeof lockpath, "%s.lock", path) >= (int)sizeof lockpath ||
        snprintf(tmp, sizeof tmp, "%s.XXXXXX", path) >= (int)sizeof tmp)
        return false;
    int lock = open(lockpath, O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (lock < 0)
        return false;
    struct stat st;
    if (fstat(lock, &st) || !S_ISREG(st.st_mode) || flock(lock, LOCK_EX)) {
        close(lock);
        return false;
    }
    struct zigma_experiments e = experimental_read();
    bool ok = false;
    if (e.valid) {
        if (!strcmp(key, "auto_wakeup"))
            e.auto_wakeup = value;
        else
            e.manual_control = value;
        int fd = mkstemp(tmp);
        if (fd >= 0) {
            char body[100];
            int n = snprintf(body, sizeof body, "{\"auto_wakeup\":%s,\"manual_control\":%s}\n",
                             e.auto_wakeup ? "true" : "false", e.manual_control ? "true" : "false");
            bool written = write(fd, body, (size_t)n) == n && !fsync(fd);
            if (close(fd))
                written = false;
            if (written && !rename(tmp, path))
                ok = true;
            if (!ok)
                unlink(tmp);
        }
    }
    flock(lock, LOCK_UN);
    close(lock);
    return ok;
}
#endif

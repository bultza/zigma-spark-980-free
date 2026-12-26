#include "zigma_app_profile.h"
#include "zigma_queue_identity.h"

/* Exact get_map_id fingerprints include the cache-base literal. Puron
 * 784fbcda: get_map_id 0x21d40 -> 0x48f6c + 0x48; recv_packet uses
 * 96 bytes at 0x48980 and system_info_init at 0x49870. */
struct map_native_profile {
    const char *name;
    uint32_t getter, base, initialized, status;
    size_t status_size;
    bool restore_supported, clear_supported;
};
static const struct map_native_profile map_profiles[] = {
    {"zigma", 0x22714, 0x4941c, 0x49d30, 0x48e24, 100, true, true},
    {"puron", 0x21d40, 0x48f6c, 0x49870, 0x48980, 96, true, true},
    {"zigma-issue04", 0x22ea0, 0x4a248, 0x4ab5c, 0x49c44, 100, true, true},
    {"zigma-uart-20261212", 0x22abc, 0x49f90, 0x4a8a4, 0x4998c, 100, true, true}};
static bool puron_map_profile(const struct map_native_profile *p) {
    return p && !strcmp(p->name, "puron");
}
/* RoboJet has a different app map cache. Read the authoritative selected ID
 * from the exact paired navigation singleton instead of borrowing offsets. */
static const struct map_native_profile robojet_map_profile = {
    "robojet-issue08", 0x1c67c, 0, 0x43e08, 0x4395c, 92, true, true};
static const struct map_native_profile issue15_map_profile = {
    "okami-issue15", 0x15fe8, 0, 0x3c7c0, 0x3c7c4, 88, true, false};
/* X-Style has no Zigma get_map_id cache. The exact app get_system_info
 * copies 92 bytes at 0x45964; navigation MultipleMap owns the selected ID. */
static const struct map_native_profile xstyle_map_profile = {
    "robojet-x-style-issue16", 0x17644, 0, 0x45e24, 0x45964, 92, true, false};
static const unsigned char xstyle_info_prefix[] = {
    0x18, 0xb1, 0x5c, 0x22, 0x01, 0x49, 0xfd, 0xf7, 0x63, 0xb9, 0x70, 0x47};

static bool xstyle_navigation_identity_fd(int fd, uint32_t *id) {
    const unsigned char singleton[] = {0x49, 0xf6, 0xe8, 0x10, 0x08, 0xb5,
                                       0xc0, 0xf2, 0x62, 0x00};
    unsigned char code[sizeof singleton], guard, again, a[4], b[4];
    if (pread(fd, code, sizeof code, 0x9a970) != sizeof code ||
        memcmp(code, singleton, sizeof code) ||
        pread(fd, &guard, 1, 0x6299e8) != 1 || guard != 1 ||
        pread(fd, a, 4, 0x629a30) != 4 || pread(fd, b, 4, 0x629a30) != 4 ||
        memcmp(a, b, 4) || u32(a) > INT32_MAX ||
        pread(fd, &again, 1, 0x6299e8) != 1 || again != guard)
        return false;
    *id = u32(a);
    return true;
}

static bool xstyle_navigation_identity(uint32_t *id) {
    DIR *dir = opendir("/proc");
    if (!dir)
        return false;
    struct dirent *entry;
    uint32_t pid = 0, candidate;
    bool duplicate = false;
    while ((entry = readdir(dir)))
        if (map_id(entry->d_name, &candidate) && candidate > 1 &&
            zigma_native_process((int)candidate, "/root/hoslam/demo_rplidar")) {
            if (pid) {
                duplicate = true;
                break;
            }
            pid = candidate;
        }
    closedir(dir);
    char hash[65], path[80];
    if (!pid || duplicate || !zones_process_hash((int)pid, "/root/hoslam/demo_rplidar", hash) ||
        strcmp(hash, "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade"))
        return false;
    snprintf(path, sizeof path, "/proc/%u/mem", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    bool ok = fd >= 0 && xstyle_navigation_identity_fd(fd, id);
    if (fd >= 0)
        close(fd);
    return ok;
}
static const unsigned char issue15_map_prefix[] = {0x18, 0xb1, 0x58, 0x22, 0x01, 0x49, 0xfd, 0xf7,
                                                   0x35, 0xbd, 0x70, 0x47, 0xc4, 0xc7, 0x03, 0x00};

static bool issue15_map_identity_fd(int fd, uint32_t *id) {
    unsigned char guard = 0, last = 0;
    uint32_t a = 0, b = 0;
    unsigned char code[8];
    const unsigned char expected[] = {0xd0, 0xf8, 0x94, 0x02, 0xd2, 0xf7, 0x4c, 0xbe};
    if (pread(fd, code, 8, 0x233f30) != 8 || memcmp(code, expected, 8) ||
        pread(fd, &guard, 1, 0x718ad8) != 1 || guard != 1 ||
        pread(fd, &a, 4, 0x718ae0 + 0x294) != 4 || pread(fd, &b, 4, 0x718ae0 + 0x294) != 4 ||
        a != b || a > INT32_MAX || pread(fd, &last, 1, 0x718ad8) != 1 || last != guard)
        return false;
    *id = a;
    return true;
}

static bool issue15_map_identity(uint32_t *id) {
    DIR *d = opendir("/proc");
    if (!d)
        return false;
    struct dirent *e;
    uint32_t pid = 0, n;
    bool duplicate = false;
    while ((e = readdir(d)))
        if (map_id(e->d_name, &n) && n > 1 &&
            zigma_native_process(n, "/root/hoslam/demo_rplidar")) {
            if (pid) {
                duplicate = true;
                break;
            }
            pid = n;
        }
    closedir(d);
    char hash[65], path[64];
    if (!pid || duplicate || !zones_process_hash(pid, "/root/hoslam/demo_rplidar", hash) ||
        strcmp(hash, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6"))
        return false;
    snprintf(path, sizeof path, "/proc/%u/mem", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    bool ok = fd >= 0 && issue15_map_identity_fd(fd, id);
    if (fd >= 0)
        close(fd);
    return ok;
}

static const unsigned char robojet_import_prefix[] = {0xf0, 0xb5, 0x04, 0x46, 0xa1, 0xb0,
                                                      0x00, 0x28, 0x38, 0xd0, 0x36, 0x49};

static bool robojet_navigation_identity_fd(int fd, uint32_t *id) {
    const unsigned char singleton[] = {0x41, 0xf6, 0x34, 0x30, 0x08, 0xb5, 0xc0, 0xf2, 0xa2, 0x00,
                                       0x03, 0x78, 0xbf, 0xf3, 0x5b, 0x8f, 0xdb, 0x07, 0x04, 0xd5,
                                       0x41, 0xf6, 0x38, 0x30, 0xc0, 0xf2, 0xa2, 0x00};
    const unsigned char getter[] = {0x60, 0x6c, 0x03, 0xb0, 0x30, 0xbd};
    unsigned char code[28], guard, a[4], b[4];
    if (pread(fd, code, sizeof singleton, 0x27bdf0) != sizeof singleton ||
        memcmp(code, singleton, sizeof singleton) ||
        pread(fd, code, sizeof getter, 0x379dec) != sizeof getter ||
        memcmp(code, getter, sizeof getter))
        return false;
    if (pread(fd, &guard, 1, 0xa21b34) != 1 || guard != 1 || pread(fd, a, 4, 0xa21b7c) != 4 ||
        pread(fd, b, 4, 0xa21b7c) != 4 || memcmp(a, b, 4) || u32(a) > INT32_MAX ||
        pread(fd, &guard, 1, 0xa21b34) != 1 || guard != 1)
        return false;
    *id = u32(a);
    return true;
}

static bool robojet_navigation_identity_process(uint32_t *id, uint32_t *process) {
    /* msg_lrpid can refer to an exited receiver thread after native respawn.
     * Resolve the unique live executable directly, then verify its exact hash. */
    DIR *dir = opendir("/proc");
    if (!dir)
        return false;
    struct dirent *entry;
    uint32_t pid = 0, candidate;
    bool duplicate = false;
    while ((entry = readdir(dir)))
        if (map_id(entry->d_name, &candidate) && candidate > 1 &&
            zigma_native_process((int)candidate, "/root/hoslam/demo_rplidar")) {
            if (pid) {
                duplicate = true;
                break;
            }
            pid = candidate;
        }
    closedir(dir);
    char hash[65];
    if (!pid || duplicate || !zones_process_hash((int)pid, "/root/hoslam/demo_rplidar", hash) ||
        strcmp(hash, "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c"))
        return false;
    char path[80];
    snprintf(path, sizeof path, "/proc/%u/mem", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return false;
    bool ok = robojet_navigation_identity_fd(fd, id);
    close(fd);
    if (ok && process)
        *process = pid;
    return ok;
}

static bool robojet_navigation_identity(uint32_t *id) {
    return robojet_navigation_identity_process(id, NULL);
}

static const struct map_native_profile *map_profile_fd(int fd) {
    unsigned char xstyle_code[sizeof xstyle_info_prefix];
    if (pread(fd, xstyle_code, sizeof xstyle_code, xstyle_map_profile.getter) ==
            sizeof xstyle_code &&
        !memcmp(xstyle_code, xstyle_info_prefix, sizeof xstyle_code))
        return &xstyle_map_profile;
    unsigned char issue15_code[sizeof issue15_map_prefix];
    if (pread(fd, issue15_code, sizeof issue15_code, issue15_map_profile.getter) ==
            sizeof issue15_code &&
        !memcmp(issue15_code, issue15_map_prefix, sizeof issue15_code))
        return &issue15_map_profile;
    unsigned char robojet_code[sizeof robojet_import_prefix];
    if (pread(fd, robojet_code, sizeof robojet_code, robojet_map_profile.getter) ==
            sizeof robojet_code &&
        !memcmp(robojet_code, robojet_import_prefix, sizeof robojet_code))
        return &robojet_map_profile;

    const unsigned char prefix[] = {1, 0x4b, 0x98, 0x6c, 0x70, 0x47, 0, 0xbf};
    for (size_t i = 0; i < sizeof(map_profiles) / sizeof(*map_profiles); i++) {
        unsigned char code[12];
        const struct map_native_profile *p = &map_profiles[i];
        if (pread(fd, code, sizeof code, p->getter) == sizeof code &&
            !memcmp(code, prefix, sizeof prefix) && u32(code + 8) == p->base)
            return p;
    }
    return NULL;
}

static int native_map_fd(const char *pidtext) {
    uint32_t pid;
    if (!map_id(pidtext, &pid) || pid < 2 ||
        !zigma_native_process((int)pid, "/root/app_server/wifi_app_server_grit"))
        return -1;
    const struct zigma_app_profile *profile = zigma_app_profile_process((int)pid);
    if (!profile)
        return -1;
    char path[80];
    snprintf(path, sizeof path, "/proc/%u/mem", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd >= 0) {
        const struct map_native_profile *mp = map_profile_fd(fd);
        if (!mp || strcmp(mp->name, profile->name)) {
            close(fd);
            return -1;
        }
    }
    return fd;
}

static bool map_initialized(int fd, const struct map_native_profile *p) {
    unsigned char b[4];
    return p && pread(fd, b, 4, p->initialized) == 4 && u32(b) == 1;
}

static bool map_identity_fd(int fd, uint32_t *id) {
    const struct map_native_profile *p = map_profile_fd(fd);
    unsigned char a[4], b[4];
    if (p == &robojet_map_profile || p == &issue15_map_profile || p == &xstyle_map_profile)
        return false;
    if (!map_initialized(fd, p) || pread(fd, a, 4, p->base + 0x48) != 4 ||
        pread(fd, b, 4, p->base + 0x48) != 4 || memcmp(a, b, 4) || !map_initialized(fd, p) ||
        u32(a) > INT32_MAX)
        return false;
    *id = u32(a);
    return true;
}

static bool map_idle_fd(int fd) {
    const struct map_native_profile *p = map_profile_fd(fd);
    unsigned char a[100], b[100];
    if (!map_initialized(fd, p) ||
        pread(fd, a, p->status_size, p->status) != (ssize_t)p->status_size ||
        pread(fd, b, p->status_size, p->status) != (ssize_t)p->status_size ||
        memcmp(a, b, p->status_size) || !map_initialized(fd, p))
        return false;
    uint32_t work = u32(a);
    return (work == 1 || work == 2 || work == 4 || work == 30 || work == 31) &&
           u32(a + (p == &issue15_map_profile ? 40 : 44)) == 0;
}

/* Navigation owns the current ID. Puron's app cache retains the old ID after
 * ClearMap. Exact 6b7b1109 getter/GOT/initialized singleton fingerprints. */
static bool puron_navigation_identity_fd(int fd, uint32_t *id) {
    const unsigned char getter[] = {0x68, 0x6c, 2, 0xb0, 0x70, 0xbd};
    const unsigned char singleton[] = {0x70, 0xb5, 0x14, 0x4c, 0x14, 0x4b, 0x7c, 0x44, 0xe5,
                                       0x58, 0x2b, 0x78, 0xbf, 0xf3, 0x5b, 0x8f, 0xdb, 7,
                                       3,    0xd5, 0x11, 0x4b, 0xe6, 0x58, 0x30, 0x46};
    unsigned char code[26], a[4], b[4], guard;
    if (pread(fd, code, sizeof getter, 0x13fba6) != sizeof getter ||
        memcmp(code, getter, sizeof getter) ||
        pread(fd, code, sizeof singleton, 0x5c474) != sizeof singleton ||
        memcmp(code, singleton, sizeof singleton))
        return false;
    if (pread(fd, a, 4, 0x3a5a24) != 4 || u32(a) != 0x3c26d0 || pread(fd, a, 4, 0x3a5d80) != 4 ||
        u32(a) != 0x3c26d4)
        return false;
    if (pread(fd, &guard, 1, 0x3c26d0) != 1 || guard != 1 || pread(fd, a, 4, 0x3c2718) != 4 ||
        pread(fd, b, 4, 0x3c2718) != 4 || memcmp(a, b, 4) || u32(a) > INT32_MAX ||
        pread(fd, &guard, 1, 0x3c26d0) != 1 || guard != 1)
        return false;
    *id = u32(a);
    return true;
}

static bool original_navigation_identity_fd(int fd, uint32_t *id) {
    /* Original Zigma MultipleMap::Instance 0x5f958 returns object 0x4669c4;
     * employer() 0x167db8 reads object+0x44. */
    const unsigned char singleton[] = {0x70, 0xb5, 0x14, 0x4c, 0x14, 0x4b, 0x7c, 0x44,
                                       0xe5, 0x58, 0x2b, 0x78, 0xbf, 0xf3, 0x5b, 0x8f};
    unsigned char code[sizeof singleton], guard, again, a[4], b[4];
    if (pread(fd, code, sizeof code, 0x5f958) != sizeof code ||
        memcmp(code, singleton, sizeof code) ||
        pread(fd, &guard, 1, 0x4669c0) != 1 || guard != 1 ||
        pread(fd, a, 4, 0x466a08) != 4 || pread(fd, b, 4, 0x466a08) != 4 ||
        memcmp(a, b, 4) || u32(a) > INT32_MAX ||
        pread(fd, &again, 1, 0x4669c0) != 1 || again != guard)
        return false;
    *id = u32(a);
    return true;
}

static bool puron_restore_navigation_hash(const char *hash) {
    return !strcmp(hash, "6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8") ||
           !strcmp(hash, "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255");
}

static bool puron_original_navigation_available(void) {
    key_t key = ftok("/", 14);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    struct msqid_ds info;
    char hash[65];
    return q >= 0 && !msgctl(q, IPC_STAT, &info) && info.msg_lrpid > 0 &&
           zigma_native_process(info.msg_lrpid, "/root/hoslam/demo_rplidar") &&
           zones_process_hash(info.msg_lrpid, "/root/hoslam/demo_rplidar", hash) &&
           !strcmp(hash, "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255");
}

static bool puron_navigation_identity(uint32_t *id) {
    key_t key = ftok("/", 14);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    struct msqid_ds info;
    if (q < 0 || msgctl(q, IPC_STAT, &info) ||
        !zigma_native_process(info.msg_lrpid, "/root/hoslam/demo_rplidar"))
        return false;
    char hash[65];
    if (!zones_process_hash(info.msg_lrpid, "/root/hoslam/demo_rplidar", hash) ||
        !puron_restore_navigation_hash(hash))
        return false;
    char path[80];
    snprintf(path, sizeof path, "/proc/%d/mem", info.msg_lrpid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return false;
    bool ok = !strcmp(hash, "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255")
                  ? original_navigation_identity_fd(fd, id)
                  : puron_navigation_identity_fd(fd, id);
    close(fd);
    return ok;
}

static bool native_identity(const char *pid, uint32_t *id) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool puron = p && !strcmp(p->name, "puron");
    bool issue15 = p == &issue15_map_profile;
    bool xstyle = p == &xstyle_map_profile;
    bool robojet = p == &robojet_map_profile;
    bool ok = (robojet || issue15 || xstyle) ? map_initialized(fd, p) : map_identity_fd(fd, id);
    close(fd);
    return ok && (xstyle    ? xstyle_navigation_identity(id)
                  : issue15 ? issue15_map_identity(id)
                  : robojet ? robojet_navigation_identity(id)
                  : puron   ? puron_navigation_identity(id)
                            : true);
}

static bool native_active(const char *pid, uint32_t *id) {
    return native_identity(pid, id) && *id > 0;
}

static bool native_idle(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    bool ok = map_idle_fd(fd);
    close(fd);
    return ok;
}

static bool puron_restore_pair_supported(void) {
    /* The raw type-24 import exists in both reviewed navigation binaries.
     * native_map_fd already checks the exact Puron app hash. */
    key_t key = ftok("/", 14);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    struct msqid_ds info;
    char hash[65];
    return q >= 0 && !msgctl(q, IPC_STAT, &info) && info.msg_lrpid > 0 &&
           zigma_native_process(info.msg_lrpid, "/root/hoslam/demo_rplidar") &&
           zones_process_hash(info.msg_lrpid, "/root/hoslam/demo_rplidar", hash) &&
           puron_restore_navigation_hash(hash);
}

static bool native_restore_supported(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool ok = p && p->restore_supported, robojet = p == &robojet_map_profile;
    close(fd);
    uint32_t id;
    if (!ok)
        return false;
    if (p == &issue15_map_profile)
        return issue15_map_identity(&id);
    if (p == &xstyle_map_profile)
        return xstyle_navigation_identity(&id);
    if (puron_map_profile(p))
        return puron_restore_pair_supported() && puron_navigation_identity(&id);
    return !robojet || robojet_navigation_identity(&id);
}

static bool native_clear_supported(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool ok = p && p->clear_supported, robojet = p == &robojet_map_profile;
    close(fd);
    uint32_t id;
    return ok && (p == &issue15_map_profile ? issue15_map_identity(&id)
                                            : !robojet || robojet_navigation_identity(&id));
}

static int native_active_command(const char *pid) {
    uint32_t id;
    if (!native_identity(pid, &id))
        return lib_error("Native active-map cache unavailable");
    cJSON *o = cJSON_CreateObject();
    char text[16];
    snprintf(text, sizeof text, "%u", id);
    cJSON_AddStringToObject(o, "id", text);
    cJSON_AddStringToObject(o, "source", "native_current_map_identity");
    cJSON_AddNumberToObject(o, "cache_read_at", time(NULL));
    int fd = native_map_fd(pid);
    cJSON_AddBoolToObject(o, "clear_all_available",
                          fd >= 0 && map_profile_fd(fd) == &issue15_map_profile);
    if (fd >= 0)
        close(fd);
    cJSON_AddBoolToObject(o, "delete_available", native_clear_supported(pid));
    cJSON_AddBoolToObject(o, "clear_available", id > 0 && native_clear_supported(pid));
    return print_json(o);
}

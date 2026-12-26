/* Native imports stage one verified hoslam_map. Most profiles use a generated
 * tar.gz; the exact Puron pair consumes the raw file through navigation IPC.
 * No caller-supplied archive, shell fragment or staging path is accepted. */
static bool restore_checksum(const struct map *m) {
    if (m->size >= 156 && u32(m->data + 4) == 1) {
        uint32_t sum = 0;
        for (size_t i = 0; i < m->size - 4; i++)
            if (i < 152 || i >= 156)
                sum += m->data[i];
        return sum == u32(m->data + 152);
    }
    if (m->size < 156 || (!m->protobuf && m->grid < 156) || (m->protobuf && u32(m->data + 4) != 2))
        return false;
    uint32_t sum = 0;
    for (size_t i = 0; i < m->size; i++)
        if (i < 152 || i >= 156)
            sum += m->data[i];
    return sum == u32(m->data + 152);
}

static uint32_t gzip_crc(const unsigned char *p, size_t len) {
    uint32_t crc = ~0u;
    for (size_t i = 0; i < len; i++) {
        crc ^= p[i];
        for (int j = 0; j < 8; j++)
            crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1)));
    }
    return ~crc;
}

static void put32(unsigned char *p, uint32_t v) {
    for (int j = 0; j < 4; j++)
        p[j] = (unsigned char)(v >> (8 * j));
}

static bool restore_package(const struct map *m, const char *dest) {
    size_t size = 512 + ((m->size + 511) / 512) * 512 + 1024;
    unsigned char *tar = calloc(size, 1);
    if (!tar)
        return false;
    memcpy(tar, "hoslam_map", 10);
    snprintf((char *)tar + 100, 8, "%07o", 0600);
    snprintf((char *)tar + 108, 8, "%07o", 0);
    snprintf((char *)tar + 116, 8, "%07o", 0);
    snprintf((char *)tar + 124, 12, "%011lo", (unsigned long)m->size);
    snprintf((char *)tar + 136, 12, "%011o", 0);
    memset(tar + 148, ' ', 8);
    tar[156] = '0';
    memcpy(tar + 257, "ustar", 5);
    memcpy(tar + 263, "00", 2);
    unsigned sum = 0;
    for (int i = 0; i < 512; i++)
        sum += tar[i];
    snprintf((char *)tar + 148, 7, "%06o", sum);
    tar[155] = ' ';
    memcpy(tar + 512, m->data, m->size);
    size_t cap = 18 + size + 5 * ((size + 65534) / 65535), off = 10;
    unsigned char *gz = malloc(cap);
    if (!gz) {
        free(tar);
        return false;
    }
    memcpy(gz, (unsigned char[]){31, 139, 8, 0, 0, 0, 0, 0, 0, 3}, 10);
    for (size_t n = 0; n < size;) {
        size_t part = size - n;
        if (part > 65535)
            part = 65535;
        gz[off++] = n + part == size ? 1 : 0;
        gz[off++] = part & 255;
        gz[off++] = part >> 8;
        gz[off++] = (~part) & 255;
        gz[off++] = ((~part) >> 8) & 255;
        memcpy(gz + off, tar + n, part);
        off += part;
        n += part;
    }
    put32(gz + off, gzip_crc(tar, size));
    put32(gz + off + 4, (uint32_t)size);
    off += 8;
    free(tar);
    int fd = open(dest, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    bool ok = fd >= 0 && write_bytes(fd, gz, off);
    free(gz);
    if (fd >= 0 && close(fd))
        ok = false;
    if (!ok)
        unlink(dest);
    return ok;
}

/* Puron navigation type 24 consumes a raw map file, not the app-server's
 * tar.gz import. This exact contract restored a v6 map with the reviewed
 * 784fbcda/6b7b1109 pair: length 132, ID, then a NUL-terminated path. */
static bool puron_restore_message(uint32_t id, const char *path, unsigned char text[4096]) {
    size_t n = path ? strlen(path) : 0;
    if (!id || id > INT32_MAX || !n || n >= 124 || path[0] != '/')
        return false;
    memset(text, 0, 4096);
    put32(text, 132);
    put32(text + 4, id);
    memcpy(text + 8, path, n + 1);
    return true;
}

static bool restore_raw_map(const struct map *m, const char *dest) {
    int fd = open(dest, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    bool ok = fd >= 0 && write_bytes(fd, m->data, m->size) && fsync(fd) == 0;
    if (fd >= 0 && close(fd))
        ok = false;
    if (!ok)
        unlink(dest);
    return ok;
}

static bool puron_restore_send(const char *pid, uint32_t expected, uint32_t target,
                               uint32_t map_version, const char *path) {
    unsigned char text[4096];
    if (!puron_restore_message(target, path, text))
        return false;
    char exe[80];
    snprintf(exe, sizeof exe, "/proc/%s/exe", pid);
    if (!map_image_hash(exe, puron_map_pair.app_sha256))
        return false;
    key_t key = ftok("/", 14);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    struct msqid_ds before, after;
    if (q < 0 || msgctl(q, IPC_STAT, &before) || before.msg_qnum != 0 ||
        before.msg_lrpid <= 0 ||
        !zigma_native_process(before.msg_lrpid, "/root/hoslam/demo_rplidar"))
        return false;
    snprintf(exe, sizeof exe, "/proc/%d/exe", before.msg_lrpid);
    char nav_hash[65];
    if (!zones_process_hash(before.msg_lrpid, "/root/hoslam/demo_rplidar", nav_hash) ||
        !puron_restore_navigation_hash(nav_hash) ||
        (map_version == 7 &&
         strcmp(nav_hash, "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255")) ||
        !zigma_same_file(exe, "/root/hoslam/demo_rplidar"))
        return false;
    uint32_t current;
    if (msgctl(q, IPC_STAT, &after) || after.msg_qnum != 0 ||
        after.msg_lrpid != before.msg_lrpid ||
        !native_identity(pid, &current) || current != expected || !native_idle(pid))
        return false;
    struct {
        long type;
        unsigned char text[4096];
    } message = {24, {0}};
    memcpy(message.text, text, sizeof text);
    return msgsnd(q, &message, sizeof message.text, IPC_NOWAIT) == 0;
}

static bool restore_format_supported(const struct map_native_profile *p, const struct map *m,
                                     bool original_navigation) {
    if (p == &issue15_map_profile)
        return m->size >= 156 && u32(m->data + 4) == 1 && u32(m->data + 20) > 0 &&
               u32(m->data + 20) <= INT32_MAX;
    /* X-Style's app accepts the tar import and forwards its extracted raw map
     * as navigation type 24. Keep all six validated relo4 blocks byte-exact. */
    if (p == &xstyle_map_profile)
        return !m->protobuf && u32(m->data + 4) == 4 && m->grid >= 156;
    if (!p || !p->restore_supported)
        return false;
    if (p == &robojet_map_profile)
        return m->protobuf && u32(m->data + 4) == 2;
    if (puron_map_profile(p))
        return !m->protobuf && (u32(m->data + 4) == 6 ||
                                (u32(m->data + 4) == 7 && original_navigation));
    return !m->protobuf && (u32(m->data + 4) == 6 || u32(m->data + 4) == 7);
}

static cJSON *restore_context(const char *pid) {
    uint32_t id;
    if (!native_restore_supported(pid) || !native_identity(pid, &id))
        return NULL;
    cJSON *o = cJSON_CreateObject();
    char text[16];
    snprintf(text, sizeof(text), "%u", id);
    cJSON_AddStringToObject(o, "id", text);
    cJSON_AddBoolToObject(o, "idle", native_idle(pid));
    int fd = native_map_fd(pid);
    const struct map_native_profile *p = fd >= 0 ? map_profile_fd(fd) : NULL;
    if (p)
        cJSON_AddStringToObject(o, "profile", p->name);
    if (fd >= 0)
        close(fd);
    struct stat log;
    if (!stat("/tmp/app_server.log", &log) && S_ISREG(log.st_mode)) {
        cJSON_AddNumberToObject(o, "log_inode", log.st_ino);
        cJSON_AddNumberToObject(o, "log_offset", log.st_size);
    }
    return o;
}

/* The native logger can retain a different TZ from the web process. */
static time_t restore_log_time(const char *line, const char *zone) {
    struct tm wall = {0};
    int year, month;
    if (sscanf(line, "[%d-%d-%d %d:%d:%d", &year, &month, &wall.tm_mday, &wall.tm_hour,
               &wall.tm_min, &wall.tm_sec) != 6)
        return 0;
    wall.tm_year = year - 1900;
    wall.tm_mon = month - 1;
    const char *current = getenv("TZ");
    char *saved = current ? strdup(current) : NULL;
    if (zone)
        setenv("TZ", zone, 1);
    else
        unsetenv("TZ");
    tzset();
    wall.tm_isdst = -1;
    time_t at = mktime(&wall);
    if (saved) {
        setenv("TZ", saved, 1);
        free(saved);
    } else
        unsetenv("TZ");
    tzset();
    return at;
}

static bool restore_process_zone(const char *pid, char zone[256], bool *present) {
    uint32_t n;
    if (!map_id(pid, &n) || n < 2)
        return false;
    char path[80];
    snprintf(path, sizeof path, "/proc/%u/environ", n);
    FILE *f = fopen(path, "rb");
    if (!f)
        return false;
    char env[65536];
    size_t len = fread(env, 1, sizeof env, f);
    bool ok = !ferror(f) && len < sizeof env;
    fclose(f);
    if (!ok)
        return false;
    *present = false;
    for (size_t i = 0; i < len;) {
        size_t size = strnlen(env + i, len - i);
        if (size == len - i)
            return false;
        if (size >= 3 && !memcmp(env + i, "TZ=", 3)) {
            if (size - 3 >= 256)
                return false;
            memcpy(zone, env + i + 3, size - 3);
            zone[size - 3] = 0;
            *present = true;
            return true;
        }
        i += size + 1;
    }
    return true;
}

static int restore_probe(const char *pid, const char *json) {
    cJSON *r = cJSON_Parse(json), *o = restore_context(pid);
    if (!o) {
        cJSON_Delete(r);
        return lib_error("Native restore context unavailable");
    }
    char zone[256];
    bool present = false, zone_known = restore_process_zone(pid, zone, &present);
    cJSON *ino = item(r, "log_inode"), *offset = item(r, "log_offset");
    FILE *f = fopen("/tmp/app_server.log", "rb");
    struct stat st;
    int result = -999;
    time_t result_at = 0;
    if (f && cJSON_IsNumber(ino) && cJSON_IsNumber(offset) && offset->valuedouble >= 0 &&
        !fstat(fileno(f), &st) && st.st_ino == (ino_t)ino->valuedouble &&
        st.st_size >= offset->valuedouble && st.st_size - offset->valuedouble <= 262144 &&
        fseeko(f, (off_t)offset->valuedouble, SEEK_SET) == 0) {
        char line[4096];
        while (fgets(line, sizeof(line), f)) {
            char *p = strstr(line, "send set map result: ");
            int value;
            if (p && sscanf(p, "send set map result: %d", &value) == 1) {
                result = value;
                result_at = zone_known ? restore_log_time(line, present ? zone : NULL) : 0;
            }
        }
    }
    if (f)
        fclose(f);
    cJSON_AddBoolToObject(o, "result_seen", result != -999);
    if (result != -999) {
        cJSON_AddBoolToObject(o, "restored", result == 0);
        cJSON_AddNumberToObject(o, "result_code", result);
    }
    if (result_at > 0)
        cJSON_AddNumberToObject(o, "result_at", result_at);
    cJSON_Delete(r);
    return print_json(o);
}

/* Legacy import removes the complete native map catalog, not just one slot.
 * Back up every valid MAP_<slot>; any unreadable entry aborts before dispatch. */
static bool restore_backup_all(int lib, cJSON *request, const char **error) {
    int source = open(string(request, "source_dir"), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    DIR *dir = source >= 0 ? fdopendir(source) : NULL;
    if (!dir) {
        if (source >= 0)
            close(source);
        *error = "Robot maps unavailable";
        return false;
    }
    struct dirent *entry;
    unsigned count = 0;
    while ((entry = readdir(dir))) {
        if (strncmp(entry->d_name, "MAP_", 4))
            continue;
        uint32_t slot;
        struct map old = {0};
        char canonical[32];
        bool parsed = map_id(entry->d_name + 4, &slot);
        snprintf(canonical, sizeof canonical, "MAP_%u", parsed ? slot : 0);
        if (!parsed || strcmp(canonical, entry->d_name) || ++count > MAX_MAPS ||
            !read_map(source, slot, &old)) {
            *error = "Existing robot map cannot be backed up";
            break;
        }
        char uid[33], id[16];
        snprintf(uid, sizeof uid, "%.24s%08x", string(request, "operation_uid"), slot);
        snprintf(id, sizeof id, "%u", slot);
        cJSON *backup = cJSON_CreateObject();
        cJSON_AddStringToObject(backup, "uid", uid);
        cJSON_AddStringToObject(backup, "id", id);
        cJSON_AddStringToObject(backup, "revision", old.revision);
        cJSON_AddStringToObject(backup, "name",
                                *string(request, "backup_name") ? string(request, "backup_name")
                                                                : "Before master restore");
        cJSON_AddStringToObject(backup, "kind", "reset_backup");
        cJSON_AddStringToObject(backup, "source_dir", string(request, "source_dir"));
        free(old.data);
        cJSON *saved = save_copy(lib, backup, error);
        cJSON_Delete(saved);
        cJSON_Delete(backup);
        if (*error)
            break;
    }
    closedir(dir);
    return !*error;
}

static int native_restore_command(const char *pid, const char *json, bool dry) {
    cJSON *r = cJSON_Parse(json);
    const char *error = NULL;
    uint32_t expected = 0, target = 0;
    struct map m = {0};
    int lib = -1, lock = -1;
    char stage[96] = {0}, archive[128] = {0};
    bool direct_puron = false;
    bool sent = false, stage_created = false;
    if (!cJSON_IsObject(r) || !uid_valid(string(r, "uid")) ||
        !uid_valid(string(r, "operation_uid")) || !map_id(string(r, "active_id"), &expected) ||
        !cJSON_IsTrue(item(r, "confirm")) || strcmp(string(r, "confirmation_text"), "RESTORE")) {
        error = "Invalid restore identity or confirmation";
        goto done;
    }
    lib = open(string(r, "library_dir"), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (lib < 0) {
        error = "Master library unavailable";
        goto done;
    }
    lock = openat(lib, ".lock", O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) {
        error = "Master library busy";
        goto done;
    }
    cJSON *meta = manifest(lib, string(r, "uid"));
    char file[48];
    lib_path(file, string(r, "uid"), "map");
    bool valid = meta && !cJSON_IsTrue(item(meta, "deleted")) &&
                 !strcmp(string(meta, "version"), string(r, "version")) &&
                 map_id(string(meta, "id"), &target) && read_named_map(lib, file, target, &m) &&
                 !strcmp(m.revision, string(meta, "revision"));
    cJSON_Delete(meta);
    if (!valid || !restore_checksum(&m)) {
        error = "Master changed or failed native integrity verification; refresh copies";
        goto done;
    }
    bool legacy = u32(m.data + 4) == 1;
    if (legacy)
        target = u32(m.data + 20);
    if (!target || target > INT32_MAX) {
        error = "Master has no valid native reference ID";
        goto done;
    }
    cJSON *decoded = preview(&m);
    if (!decoded) {
        error = "Master cannot be decoded";
        goto done;
    }
    cJSON_Delete(decoded);
    if (!dry) {
        if (!native_restore_supported(pid)) {
            error = "Native restore is not validated for this firmware";
            goto done;
        }
        int profile_fd = native_map_fd(pid);
        const struct map_native_profile *profile =
            profile_fd >= 0 ? map_profile_fd(profile_fd) : NULL;
        bool format_ok = restore_format_supported(
            profile, &m, puron_map_profile(profile) && puron_original_navigation_available());
        direct_puron = puron_map_profile(profile);
        if (profile_fd >= 0)
            close(profile_fd);
        if (!format_ok) {
            error = "Map format is not supported by this native firmware";
            goto done;
        }
        uint32_t now;
        if (!native_identity(pid, &now) || now != expected || !native_idle(pid)) {
            error = "Robot must be idle with unchanged map identity";
            goto done;
        }
        struct stat st;
        const char *reserved[] = {"/tmp/tmp.tar", "/tmp/tmp.tar.gz", "/tmp/hoslam_map"};
        for (int i = 0; i < 3; i++)
            if (lstat(reserved[i], &st) == 0 || errno != ENOENT) {
                error = "Native import workspace is occupied; no restore sent";
                goto done;
            }
        if (legacy) {
            if (!restore_backup_all(lib, r, &error))
                goto done;
        } else {
            int source = open(string(r, "source_dir"), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
            if (source < 0) {
                error = "Robot maps unavailable";
                goto done;
            }
            /* Back up both the current map and any saved map sharing the imported ID. */
            uint32_t ids[] = {expected, target};
            for (int i = 0; i < 2 && !error; i++) {
                if ((i == 0 && !ids[i]) || (i == 1 && target == expected))
                    continue;
                struct map old;
                bool exists = read_map(source, ids[i], &old);
                if (!exists) {
                    char name[32];
                    snprintf(name, sizeof(name), "MAP_%u", ids[i]);
                    if (ids[i] == expected ||
                        fstatat(source, name, &st, AT_SYMLINK_NOFOLLOW) == 0 || errno != ENOENT)
                        error = "Existing robot map cannot be backed up";
                    continue;
                }
                cJSON *backup = cJSON_CreateObject();
                char id[16];
                snprintf(id, sizeof(id), "%u", ids[i]);
                cJSON_AddStringToObject(backup, "id", id);
                cJSON_AddStringToObject(backup, "revision", old.revision);
                cJSON_AddStringToObject(
                    backup, "uid", string(r, i == 0 ? "active_backup_uid" : "target_backup_uid"));
                cJSON_AddStringToObject(backup, "name", "Before master restore");
                cJSON_AddStringToObject(backup, "source_dir", string(r, "source_dir"));
                cJSON_AddStringToObject(backup, "kind", "reset_backup");
                free(old.data);
                cJSON *saved = save_copy(lib, backup, &error);
                cJSON_Delete(saved);
                cJSON_Delete(backup);
            }
            close(source);
            if (error)
                goto done;
        }
    }
    struct statvfs space;
    if (statvfs("/tmp", &space) ||
        (uint64_t)space.f_bavail * space.f_frsize < 4 * m.size + LIB_RESERVE) {
        error = "Not enough temporary space to restore safely";
        goto done;
    }
    snprintf(stage, sizeof(stage), "/tmp/zigma-restore-%s", string(r, "operation_uid"));
    if (mkdir(stage, 0700)) {
        error = "Restore operation already staged; no automatic retry";
        goto done;
    }
    stage_created = true;
    snprintf(archive, sizeof(archive), "%s/%s", stage,
             direct_puron && !dry ? "hoslam_map" : "map.tar.gz");
    if (!(direct_puron && !dry ? restore_raw_map(&m, archive) : restore_package(&m, archive))) {
        error = "Restore package could not be written";
        goto done;
    }
    cJSON *payload = cJSON_CreateObject();
    cJSON_AddStringToObject(payload, "ProtocolVersion", "1.0");
    cJSON_AddStringToObject(payload, "cmd_origin", "app");
    char id[16];
    snprintf(id, sizeof(id), "%u", target);
    cJSON_AddStringToObject(payload, "HisMapId", id);
    cJSON_AddStringToObject(payload, "HisFilePath", archive);
    if (dry) {
        cJSON_AddBoolToObject(payload, "dry_run", true);
        free(m.data);
        flock(lock, LOCK_UN);
        close(lock);
        close(lib);
        cJSON_Delete(r);
        return print_json(payload);
    }
    uint32_t last;
    if (!native_identity(pid, &last) || last != expected || !native_idle(pid)) {
        cJSON_Delete(payload);
        error = "Robot context changed; no restore sent";
        goto done;
    }
    char *wire = cJSON_PrintUnformatted(payload);
    cJSON_Delete(payload);
    if (!wire) {
        error = "Restore encoding failed";
        goto done;
    }

    struct {
        long type;
        char text[4096];
    } message = {9, {0}};

    snprintf(message.text, sizeof(message.text), "%s", wire);
    free(wire);
    bool dispatched = false;
    if (direct_puron) {
        dispatched = puron_restore_send(pid, expected, target, u32(m.data + 4), archive);
    } else {
        key_t key = ftok("/", 1);
        int q = key == (key_t)-1 ? -1 : msgget(key, 0);
        /* Bind the outgoing app queue to the reviewed process, too. */
        struct msqid_ds receiver;
        uint32_t requested_pid = 0;
        char receiver_task[96];
        struct stat receiver_st;
        if (q < 0 || !map_id(pid, &requested_pid) || msgctl(q, IPC_STAT, &receiver) ||
            receiver.msg_lrpid <= 0) {
            error = "Native app queue identity changed; no restore sent";
            goto done;
        }
        snprintf(receiver_task, sizeof receiver_task, "/proc/%u/task/%d", requested_pid,
                 receiver.msg_lrpid);
        if (stat(receiver_task, &receiver_st) || !S_ISDIR(receiver_st.st_mode)) {
            error = "Native app queue receiver changed; no restore sent";
            goto done;
        }
        dispatched = msgsnd(q, &message, sizeof(message.text), IPC_NOWAIT) == 0;
    }
    if (!dispatched) {
        error = direct_puron ? "Puron navigation queue busy or identity changed; no restore sent"
                             : "Restore was not dispatched; backups kept";
        goto done;
    }
    sent = true;
done:
    free(m.data);
    if (lock >= 0) {
        flock(lock, LOCK_UN);
        close(lock);
    }
    if (lib >= 0)
        close(lib);
    cJSON_Delete(r);
    if (!sent) {
        if (*archive)
            unlink(archive);
        if (stage_created)
            rmdir(stage);
        return lib_error(error ? error : "Restore failed");
    }
    cJSON *out = cJSON_CreateObject();
    cJSON_AddBoolToObject(out, "accepted", true);
    cJSON_AddStringToObject(out, "result", "delivered_to_local_queue");
    return print_json(out);
}

/* Remove only our completed import's byte-identical extraction. Never remove
 * an unknown vendor workspace or an archive that may still be in flight. */
static int restore_cleanup(const char *pid, const char *json) {
    cJSON *r = cJSON_Parse(json);
    uint32_t id, current;
    struct map expected = {0}, raw = {0};
    int lib = -1, tmp = -1;
    bool ok = false;
    char name[48], stage[96], archive[128];
    struct stat st;
    if (!uid_valid(string(r, "uid")) || !uid_valid(string(r, "operation_uid")) ||
        !map_id(string(r, "id"), &id) || !id ||
        (strcmp(string(r, "phase"), "new_map_observed") &&
         strcmp(string(r, "phase"), "native_restored")) ||
        !cJSON_IsTrue(item(r, "native_confirmed")) || !native_identity(pid, &current) ||
        current != id || !native_idle(pid))
        goto done;
    snprintf(stage, sizeof stage, "/tmp/zigma-restore-%s", string(r, "operation_uid"));
    bool direct_puron = native_is_puron(pid);
    snprintf(archive, sizeof archive, "%s/%s", stage,
             direct_puron ? "hoslam_map" : "map.tar.gz");
    if (!direct_puron) {
        const char *reserved[] = {archive, "/tmp/tmp.tar", "/tmp/tmp.tar.gz"};
        for (size_t i = 0; i < 3; i++)
            if (!lstat(reserved[i], &st) || errno != ENOENT)
                goto done;
    }
    lib = open(string(r, "library_dir"), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    tmp = open(direct_puron ? stage : "/tmp", O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (lib < 0 || tmp < 0)
        goto done;
    lib_path(name, string(r, "uid"), "map");
    if (!read_named_map(lib, name, id, &expected) || !read_named_map(tmp, "hoslam_map", id, &raw) ||
        expected.size != raw.size || memcmp(expected.data, raw.data, raw.size))
        goto done;
    ok = !unlinkat(tmp, "hoslam_map", 0);
    if (ok)
        rmdir(stage);
done:
    free(expected.data);
    free(raw.data);
    if (lib >= 0)
        close(lib);
    if (tmp >= 0)
        close(tmp);
    cJSON_Delete(r);
    cJSON *o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "cleaned", ok);
    return print_json(o);
}

/* Issue15 ClearMap (app 0x1a86c) is a catalog-wide operation, never an
 * individual delete. Dispatch through the native app; acceptance is not completion. */
static bool issue15_clear_request(cJSON *r, uint32_t *id) {
    return cJSON_IsObject(r) && cJSON_IsTrue(item(r, "confirm")) &&
           !strcmp(string(r, "confirmation_text"), "CLEAR ALL") &&
           uid_valid(string(r, "operation_uid")) && map_id(string(r, "active_id"), id) &&
           (!item(r, "backup") || cJSON_IsBool(item(r, "backup")));
}

static cJSON *issue15_inventory(const char *path) {
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    DIR *d = fd >= 0 ? fdopendir(fd) : NULL;
    if (!d) {
        if (fd >= 0)
            close(fd);
        return NULL;
    }
    cJSON *o = cJSON_CreateObject();
    struct dirent *e;
    unsigned count = 0;
    bool ok = true;
    errno = 0;
    while ((e = readdir(d))) {
        if (strncmp(e->d_name, "MAP_", 4))
            continue;
        uint32_t slot;
        struct map m;
        char canonical[32];
        if (!map_id(e->d_name + 4, &slot)) {
            ok = false;
            break;
        }
        snprintf(canonical, sizeof canonical, "MAP_%u", slot);
        if (strcmp(canonical, e->d_name) || ++count > MAX_MAPS || !read_map(fd, slot, &m)) {
            ok = false;
            break;
        }
        cJSON_AddStringToObject(o, e->d_name, m.revision);
        free(m.data);
        errno = 0;
    }
    if (errno)
        ok = false;
    closedir(d);
    if (!ok) {
        cJSON_Delete(o);
        return NULL;
    }
    return o;
}

static bool issue15_clear_context(const char *pid, uint32_t expected) {
    int fd = native_map_fd(pid);
    bool ok = fd >= 0 && map_profile_fd(fd) == &issue15_map_profile;
    if (fd >= 0)
        close(fd);
    uint32_t now;
    return ok && native_identity(pid, &now) && now == expected && native_idle(pid);
}

static int issue15_clear_all(const char *pid, const char *json, bool dry) {
    cJSON *r = cJSON_Parse(json), *before = NULL, *after = NULL;
    uint32_t expected = 0, pidnum = 0;
    const char *error = NULL;
    int lib = -1, lock = -1;
    bool sent = false;
    legacy_preview_only = true;
    if (!issue15_clear_request(r, &expected)) {
        error = "Clear all requires explicit CLEAR ALL confirmation and a valid reference";
        goto done;
    }
    if (dry) {
        cJSON_Delete(r);
        cJSON *o = cJSON_CreateObject();
        cJSON_AddStringToObject(o, "scope", "all_native_maps");
        cJSON_AddStringToObject(o, "WorkStatus", "ClearMap");
        return print_json(o);
    }
    if (!map_id(pid, &pidnum) || !issue15_clear_context(pid, expected)) {
        error = "Issue15 map identity or idle state changed; nothing sent";
        goto done;
    }
    before = issue15_inventory(string(r, "source_dir"));
    if (!before) {
        error = "Map inventory unreadable; nothing sent";
        goto done;
    }
    if (!cJSON_IsFalse(item(r, "backup"))) {
        lib = open(string(r, "library_dir"), O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        lock = lib >= 0 ? openat(lib, ".lock", O_RDWR | O_CREAT | O_NOFOLLOW, 0600) : -1;
        if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) {
            error = "Map library unavailable; nothing sent";
            goto done;
        }
        if (!restore_backup_all(lib, r, &error))
            goto done;
    }
    after = issue15_inventory(string(r, "source_dir"));
    if (!after || !cJSON_Compare(before, after, true)) {
        error = "Map catalog changed; nothing sent, backups kept";
        goto done;
    }
    key_t key = ftok("/", 1);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    if (q < 0 || !robojet_map_queue_owner(q, pidnum) || !issue15_clear_context(pid, expected)) {
        error = "Native receiver or map changed; nothing sent";
        goto done;
    }

    struct {
        long type;
        char text[4096];
    } message = {
        1, "{\"ProtocolVersion\":\"1.0\",\"cmd_origin\":\"app\",\"WorkStatus\":\"ClearMap\"}"};

    if (msgsnd(q, &message, sizeof message.text, IPC_NOWAIT)) {
        error = "Clear all not dispatched; backups kept";
        goto done;
    }
    sent = true;
done:
    if (lock >= 0) {
        flock(lock, LOCK_UN);
        close(lock);
    }
    if (lib >= 0)
        close(lib);
    cJSON_Delete(before);
    cJSON_Delete(after);
    cJSON_Delete(r);
    if (!sent)
        return lib_error(error ? error : "Clear all not sent");
    cJSON *o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "accepted", true);
    cJSON_AddStringToObject(o, "scope", "all_native_maps");
    cJSON_AddStringToObject(o, "phase", "dispatched");
    cJSON_AddBoolToObject(o, "completion_confirmed", false);
    return print_json(o);
}

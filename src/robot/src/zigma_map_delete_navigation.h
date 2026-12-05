/* Shared type-27 transport, based on isabekov PR #35 (d66fc08).
 * Zigma b10fc7b4: queue14 at 0x75d5c, type27 at 0x75e72,
 * ID at message+8 at 0x76f64; nonzero inactive ID -> 0xb62c8.
 * Issue04 1b2751ef uses the same length/ID contract. */
/* Exact app/navigation pair whose navigation type-27 receiver reads the map ID
 * at payload+4. Shared by every family that bypasses the app's JSON handler. */
struct navigation_map_pair {
    const char *family, *app_sha256, *navigation_sha256, *result;
};

static bool navigation_delete_message(uint32_t target, uint32_t active, unsigned char text[4096]) {
    if (!target || target > INT32_MAX || active > INT32_MAX || target == active)
        return false;
    memset(text, 0, 4096);
    text[0] = 8;
    for (int i = 0; i < 4; i++)
        text[4 + i] = (unsigned char)(target >> (8 * i));
    return true;
}

static int navigation_map_send(const char *pid, const struct navigation_map_pair *pair,
                               uint32_t active, const unsigned char text[4096]) {
    struct {
        long type;
        unsigned char text[4096];
    } message = {27, {0}};

    memcpy(message.text, text, sizeof message.text);
    char path[80], error[96];
    snprintf(path, sizeof path, "/proc/%s/exe", pid);
    if (!map_image_hash(path, pair->app_sha256)) {
        snprintf(error, sizeof error, "Unsupported %s app-server; nothing sent", pair->family);
        return lib_error(error);
    }
    key_t key = ftok("/", 14);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    struct msqid_ds info;
    if (q < 0 || msgctl(q, IPC_STAT, &info) ||
        !zigma_native_process(info.msg_lrpid, "/root/hoslam/demo_rplidar")) {
        snprintf(error, sizeof error, "%s navigation receiver unavailable; nothing sent",
                 pair->family);
        return lib_error(error);
    }
    snprintf(path, sizeof path, "/proc/%d/exe", info.msg_lrpid);
    if (!map_image_hash(path, pair->navigation_sha256)) {
        snprintf(error, sizeof error, "Unsupported %s navigation; nothing sent", pair->family);
        return lib_error(error);
    }
    struct msqid_ds again;
    uint32_t now;
    if (msgctl(q, IPC_STAT, &again) || again.msg_lrpid != info.msg_lrpid ||
        !zigma_native_process(again.msg_lrpid, "/root/hoslam/demo_rplidar") ||
        !zigma_same_file(path, "/root/hoslam/demo_rplidar") || !native_identity(pid, &now) ||
        now != active || !native_idle(pid))
        return lib_error("Robot or map changed; nothing sent");
    if (msgsnd(q, &message, sizeof message.text, IPC_NOWAIT))
        return lib_error("Deletion not dispatched");
    cJSON *o = cJSON_CreateObject();
    cJSON_AddBoolToObject(o, "accepted", true);
    cJSON_AddStringToObject(o, "result", pair->result);
    return print_json(o);
}

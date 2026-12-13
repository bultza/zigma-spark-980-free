/* Zigma Issue04 (app 8084000b, navigation 1b2751ef): the JSON deletion route
 * cannot work. App parse_map_cmd 0x20dec logs the DelHismapIds count and each
 * ID with "%s" but passes integers, so any non-empty list faults in sys_log
 * before dispatch. The crash restarts the app server, whose first sys_log
 * deletes /tmp/app_server.log, so no "cmd = del_local_map" line survives. Even
 * without the fault it would send the bare ID at payload+0, while navigation
 * reads it at payload+4 (zero there means delete-all).
 *
 * Send the navigation frame directly instead, as for Puron: queue ftok("/",14),
 * type 27, uint32 length followed by uint32 target ID, zero-filled remainder.
 * Navigation app_ctrl_msg_receive_func handles type 0x1b by reading the ID at
 * payload+4; a non-zero ID that is not the employed map goes to
 * Relocation_localMapDelete(id). The app's own working ClearMap path sends the
 * same {length, ID} layout, so clearing the active map stays on the app JSON
 * route. Never ID zero; never the active map. */

static const struct navigation_map_pair issue04_map_pair = {
    "Issue04", "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c",
    "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664",
    "delivered_to_issue04_navigation_queue"};

/* UART app 0x20a3c has the same deletion logging defect. Its navigation
 * type27 receiver 0x87d2e reads ID at message+8 (payload+4). */
static const struct navigation_map_pair uart_map_pair = {
    "UART", "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc",
    "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607",
    "delivered_to_uart_navigation_queue"};

static bool native_is_issue04(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool yes = p && (!strcmp(p->name, "zigma-issue04") || !strcmp(p->name, "zigma-uart-20261212"));
    close(fd);
    return yes;
}

static int issue04_map_dispatch(const char *pid, uint32_t target, uint32_t active) {
    unsigned char text[4096];
    /* Same safety rules and wire layout as Puron: non-zero, non-active ID at +4. */
    if (!navigation_delete_message(target, active, text))
        return lib_error("Unsafe map deletion identity; nothing sent");
    int fd = native_map_fd(pid);
    if (fd < 0)
        return lib_error("App-server identity unavailable; nothing sent");
    const struct map_native_profile *profile = map_profile_fd(fd);
    const struct navigation_map_pair *pair =
        profile && !strcmp(profile->name, "zigma-uart-20261212") ? &uart_map_pair
                                                                 : &issue04_map_pair;
    close(fd);
    return navigation_map_send(pid, pair, active, text);
}

/* Original Zigma app/navigation pair, shared by Ciccia, Ciccio, Caccamora,
 * Issue01b and Issue10. Keep active-map ClearMap on its existing app route. */
static const struct navigation_map_pair zigma_map_pair = {
    "Zigma", "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a",
    "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255",
    "delivered_to_zigma_navigation_queue"};

static bool native_is_zigma(const char *pid) {
    int fd = native_map_fd(pid);
    if (fd < 0)
        return false;
    const struct map_native_profile *p = map_profile_fd(fd);
    bool yes = p && !strcmp(p->name, "zigma");
    close(fd);
    return yes;
}

static int zigma_map_dispatch(const char *pid, uint32_t target, uint32_t active) {
    unsigned char text[4096];
    if (!navigation_delete_message(target, active, text))
        return lib_error("Unsafe map deletion identity; nothing sent");
    return navigation_map_send(pid, &zigma_map_pair, active, text);
}

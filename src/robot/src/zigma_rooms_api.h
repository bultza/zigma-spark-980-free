#ifndef ZIGMA_ROOMS_API_H
#define ZIGMA_ROOMS_API_H
/* Room segmentation for the web API. Included by zigma_agent.c only.
 *
 * Rooms are read from the newest zigma-core snapshot (including the retained
 * room-snapshot.json) whose room_zone_info belongs to the displayed map and
 * current receiver generation. Map frames and split/merge results both carry
 * the full room list; zone_info_rsp can carry an empty list, so an empty list
 * never replaces a known one. Native
 * room units are grid cells x10 from MapOrigin on both axes (the app server
 * already negated y). A split or merge is confirmed only when a later snapshot
 * shows a different room list after the correlated factory result. */
#define ZIGMA_ROOMS_LIMITS_ONLY
#include "zigma_rooms_command.h"

#define ROOMS_CONFIRM_S 20
#define ROOMS_MAX_POINTS 512

static const char *core_dir = "/tmp/zigma-core";

static bool rooms_supported(cJSON *st) {
    return !reset_waiting() && zones_bin && strcmp(mode, "demo") &&
           !strcmp(str(st, "app_server_profile", ""), "zigma-issue04");
}

static double rooms_number(cJSON *o, const char *k, double fallback) {
    cJSON *v = get(o, k);
    return cJSON_IsNumber(v) && isfinite(v->valuedouble) ? v->valuedouble : fallback;
}

/* Newest core document that carries a non-empty room list. */
static cJSON *rooms_snapshot(void) {
    char file[600];
    snprintf(file, sizeof file, "%s/health.json", core_dir);
    char *raw = read_file(file, 16384);
    cJSON *health = raw ? strict_json(raw) : NULL;
    free(raw);
    if (!cJSON_IsObject(health) || strcmp(str(health, "phase", ""), "receiving")) {
        cJSON_Delete(health);
        return NULL;
    }
    const char *names[] = {"room-snapshot.json", "spatial.json", "raster.json"};
    cJSON *best = NULL;
    for (int i = 0; i < 3; i++) {
        snprintf(file, sizeof file, "%s/%s", core_dir, names[i]);
        raw = read_file(file, 4 * 1024 * 1024);
        cJSON *o = raw ? strict_json(raw) : NULL;
        free(raw);
        cJSON *rooms = get(o, "room_zone_info");
        if (!cJSON_IsArray(rooms) || !cJSON_GetArraySize(rooms) ||
            !cJSON_IsString(get(o, "map_id")) ||
            rooms_number(o, "receiver_pid", -1) != rooms_number(health, "pid", -2) ||
            rooms_number(o, "receiver_start_ticks", -1) !=
                rooms_number(health, "start_ticks", -2) ||
            (best && rooms_number(o, "received_monotonic_ms", 0) <=
                         rooms_number(best, "received_monotonic_ms", 0))) {
            cJSON_Delete(o);
            continue;
        }
        cJSON_Delete(best);
        best = o;
    }
    cJSON_Delete(health);
    return best;
}

static cJSON *rooms_context(cJSON *map, const char *signature) {
    cJSON *c = cJSON_CreateObject();
    cJSON_AddStringToObject(c, "map_id", str(map, "map_id", ""));
    cJSON_AddItemToObject(c, "width", cJSON_Duplicate(get(map, "width"), 1));
    cJSON_AddItemToObject(c, "height", cJSON_Duplicate(get(map, "height"), 1));
    cJSON_AddItemToObject(c, "map_origin", cJSON_Duplicate(get(map, "map_origin"), 1));
    cJSON_AddStringToObject(c, "room_signature", signature);
    return c;
}

/* FNV-1a over room ids and outlines; detects any change to the room list. */
static void rooms_signature(cJSON *rooms, char out[17]) {
    unsigned long long h = 1469598103934665603ULL;
    cJSON *r;
    cJSON_ArrayForEach(r, rooms) {
        /* Geometry only: result documents repeat rooms with other policy fields. */
        cJSON *g = cJSON_CreateArray();
        cJSON_AddItemToArray(g, cJSON_Duplicate(get(r, "room_id"), 1));
        cJSON_AddItemToArray(g, cJSON_Duplicate(get(r, "room_point_x"), 1));
        cJSON_AddItemToArray(g, cJSON_Duplicate(get(r, "room_point_y"), 1));
        char *s = cJSON_PrintUnformatted(g);
        cJSON_Delete(g);
        for (const char *p = s ? s : ""; *p; p++)
            h = (h ^ (unsigned char)*p) * 1099511628211ULL;
        free(s);
        h = (h ^ 0xff) * 1099511628211ULL;
    }
    snprintf(out, 17, "%016llx", h);
}

/* Converts one factory room into grid points; NULL when malformed. */
static cJSON *rooms_room(cJSON *in, double ox, double oy) {
    cJSON *id = get(in, "room_id"), *xs = get(in, "room_point_x"), *ys = get(in, "room_point_y");
    int n = cJSON_GetArraySize(xs);
    if (!cJSON_IsNumber(id) || id->valuedouble != floor(id->valuedouble) || id->valuedouble < 0 ||
        id->valuedouble > ROOMS_MAX_ID || n < 3 || n > ROOMS_MAX_POINTS ||
        n != cJSON_GetArraySize(ys))
        return NULL;
    cJSON *o = cJSON_CreateObject(), *points = cJSON_CreateArray();
    cJSON_AddNumberToObject(o, "room_id", id->valuedouble);
    for (int i = 0; i < n; i++) {
        cJSON *x = cJSON_GetArrayItem(xs, i), *y = cJSON_GetArrayItem(ys, i);
        if (!cJSON_IsNumber(x) || !cJSON_IsNumber(y) || !isfinite(x->valuedouble) ||
            !isfinite(y->valuedouble) || fabs(x->valuedouble) > ROOMS_MAX_UNITS ||
            fabs(y->valuedouble) > ROOMS_MAX_UNITS) {
            cJSON_Delete(points);
            cJSON_Delete(o);
            return NULL;
        }
        cJSON *p = cJSON_CreateObject();
        cJSON_AddNumberToObject(p, "x", x->valuedouble / 10.0 + ox);
        cJSON_AddNumberToObject(p, "y", y->valuedouble / 10.0 + oy);
        cJSON_AddItemToArray(points, p);
    }
    cJSON_AddItemToObject(o, "points", points);
    cJSON *order = get(in, "clean_order");
    if (cJSON_IsNumber(order))
        cJSON_AddNumberToObject(o, "clean_order", order->valuedouble);
    const char *objects[] = {"clean_policy", "mop_policy", NULL};
    for (int i = 0; objects[i]; i++)
        if (cJSON_IsObject(get(in, objects[i])))
            cJSON_AddItemToObject(o, objects[i], cJSON_Duplicate(get(in, objects[i]), 1));
    return o;
}

/* Resolves a pending split/merge against the latest room list. */
static void rooms_resolve(cJSON *doc) {
    cJSON *op = get(state, "room_operation");
    if (!cJSON_IsObject(op) || strcmp(str(op, "phase", ""), "waiting"))
        return;
    double sent = rooms_number(op, "dispatched_at", 0), now = (double)time(NULL);
    const char *phase = NULL;
    if (cJSON_IsTrue(get(doc, "available")) &&
        !strcmp(str(doc, "map_id", ""), str(op, "map_id", "")) &&
        rooms_number(doc, "received_at", 0) >= sent &&
        strcmp(str(doc, "signature", ""), str(op, "base_signature", "")))
        phase = "applied";
    else if (now - rooms_number(op, "waiting_since", sent) >= ROOMS_CONFIRM_S || now < sent)
        phase = "unconfirmed";
    if (!phase)
        return;
    setstr(op, "phase", phase);
    setnum(op, "resolved_at", now);
    event("map", !strcmp(phase, "applied")
                     ? "Robot returned a changed room list"
                     : "Updated room geometry was not observed after the request");
    save_state();
}

static cJSON *rooms_document(void) {
    cJSON *o = cJSON_CreateObject(), *st = status_json(), *map = NULL, *snap = NULL;
    cJSON_AddBoolToObject(o, "available", false);
    cJSON_AddBoolToObject(o, "editable", false);
    if (!rooms_supported(st)) {
        setstr(o, "reason", "unsupported");
        goto done;
    }
    map = demo_map();
    cJSON *origin = get(map, "map_origin");
    if (!cJSON_IsTrue(get(map, "available")) || cJSON_IsTrue(get(map, "reset_pending")) ||
        !*str(map, "map_id", "") || cJSON_GetArraySize(origin) != 2 ||
        !cJSON_IsNumber(cJSON_GetArrayItem(origin, 0)) ||
        !cJSON_IsNumber(cJSON_GetArrayItem(origin, 1))) {
        setstr(o, "reason", "map_unavailable");
        goto done;
    }
    snap = rooms_snapshot();
    if (!snap || strcmp(str(snap, "map_id", ""), str(map, "map_id", ""))) {
        setstr(o, "reason", "rooms_unavailable");
        goto done;
    }
    double ox = cJSON_GetArrayItem(origin, 0)->valuedouble,
           oy = cJSON_GetArrayItem(origin, 1)->valuedouble;
    cJSON *rooms = cJSON_CreateArray(), *r;
    cJSON_ArrayForEach(r, get(snap, "room_zone_info")) {
        cJSON *room = rooms_room(r, ox, oy);
        if (!room) {
            cJSON_Delete(rooms);
            setstr(o, "reason", "rooms_malformed");
            goto done;
        }
        cJSON_AddItemToArray(rooms, room);
    }
    char signature[17];
    rooms_signature(get(snap, "room_zone_info"), signature);
    setbool(o, "available", true);
    setstr(o, "map_id", str(map, "map_id", ""));
    cJSON_AddItemToObject(o, "map_context", rooms_context(map, signature));
    cJSON_AddNumberToObject(o, "received_at", rooms_number(snap, "received_at", 0));
    cJSON_AddStringToObject(o, "signature", signature);
    cJSON_AddItemToObject(o, "rooms", rooms);
    const char *work = str(st, "working_status", "unknown");
    bool idle = !strcmp(work, "Standby") || !strcmp(work, "Hibernating") ||
                !strcmp(work, "PileCharging") || !strcmp(work, "DirCharging") ||
                !strcmp(work, "CleanDone");
    bool linked = cJSON_IsTrue(get(st, "fresh")) || (cJSON_IsTrue(get(st, "cache_available")) &&
                                                     cJSON_IsTrue(get(st, "local_link_active")));
    setbool(o, "editable", idle && linked && !strcmp(str(st, "error", ""), "NoError"));
done:
    rooms_resolve(o);
    cJSON *op = get(state, "room_operation");
    if (cJSON_IsObject(op))
        cJSON_AddItemToObject(o, "operation", cJSON_Duplicate(op, 1));
    cJSON_Delete(snap);
    cJSON_Delete(map);
    cJSON_Delete(st);
    return o;
}

static bool rooms_has(cJSON *doc, double id) {
    cJSON *r;
    cJSON_ArrayForEach(r, get(doc, "rooms")) if (rooms_number(r, "room_id", -1) == id) return true;
    return false;
}

static bool rooms_id(cJSON *v, cJSON *doc, long *out) {
    if (!cJSON_IsNumber(v) || v->valuedouble != floor(v->valuedouble) || v->valuedouble < 0 ||
        v->valuedouble > ROOMS_MAX_ID || !rooms_has(doc, v->valuedouble))
        return false;
    *out = (long)v->valuedouble;
    return true;
}

/* room_split {room_id, line:[{x,y},{x,y}]}, room_merge {room_ids:[a,b]},
 * room_clean {rooms:[{room_id,times}]}; all carry map_context. */
static bool issue_rooms(const char *action, cJSON *body, char *err, size_t cap) {
    cJSON *doc = rooms_document(), *context = get(body, "map_context");
    char values[ROOMS_MAX_SELECTED + 1][32], *args[ROOMS_MAX_SELECTED + 5];
    int argc = 0;
    bool ok = false, clean = !strcmp(action, "room_clean");
    if (!cJSON_IsTrue(get(doc, "available"))) {
        snprintf(err, cap, "Rooms are not available for this robot or map");
        goto done;
    }
    if (!cJSON_IsObject(context) || !cJSON_Compare(context, get(doc, "map_context"), 1)) {
        snprintf(err, cap, "The map changed. Select the rooms again");
        goto done;
    }
    if (!cJSON_IsTrue(get(doc, "editable"))) {
        snprintf(err, cap, "The robot must be idle or docked, without errors");
        goto done;
    }
    if (!clean && !strcmp(str(get(doc, "operation"), "phase", ""), "waiting")) {
        snprintf(err, cap, "The previous room change is still waiting for the robot");
        goto done;
    }
    args[argc++] = (char *)zones_bin;
    args[argc++] = "--rooms";
    if (!strcmp(action, "room_split")) {
        cJSON *line = get(body, "line");
        long id;
        if (!rooms_id(get(body, "room_id"), doc, &id) || cJSON_GetArraySize(line) != 2) {
            snprintf(err, cap, "Select one room and draw a line across it");
            goto done;
        }
        cJSON *origin = get(get(doc, "map_context"), "map_origin");
        double w = rooms_number(get(doc, "map_context"), "width", 0),
               h = rooms_number(get(doc, "map_context"), "height", 0), xy[4];
        for (int i = 0; i < 4; i++) {
            cJSON *p = cJSON_GetArrayItem(line, i / 2), *v = get(p, i % 2 ? "y" : "x");
            double limit = i % 2 ? h : w;
            if (!cJSON_IsNumber(v) || !isfinite(v->valuedouble) || v->valuedouble < 0 ||
                v->valuedouble > limit) {
                snprintf(err, cap, "The split line must lie inside the map");
                goto done;
            }
            xy[i] = round((v->valuedouble - cJSON_GetArrayItem(origin, i % 2)->valuedouble) * 10.0);
        }
        if (hypot(xy[2] - xy[0], xy[3] - xy[1]) < 20) {
            snprintf(err, cap, "Draw a longer split line");
            goto done;
        }
        args[argc++] = "split";
        snprintf(values[0], sizeof values[0], "%ld", id);
        args[argc++] = values[0];
        for (int i = 0; i < 4; i++) {
            snprintf(values[i + 1], sizeof values[0], "%.0f", xy[i]);
            args[argc++] = values[i + 1];
        }
    } else if (!strcmp(action, "room_merge")) {
        cJSON *ids = get(body, "room_ids");
        long a, b;
        if (cJSON_GetArraySize(ids) != 2 || !rooms_id(cJSON_GetArrayItem(ids, 0), doc, &a) ||
            !rooms_id(cJSON_GetArrayItem(ids, 1), doc, &b) || a == b) {
            snprintf(err, cap, "Select two different rooms to merge");
            goto done;
        }
        args[argc++] = "merge";
        snprintf(values[0], sizeof values[0], "%ld", a);
        snprintf(values[1], sizeof values[1], "%ld", b);
        args[argc++] = values[0];
        args[argc++] = values[1];
    } else {
        cJSON *rooms = get(body, "rooms"), *r;
        int n = cJSON_GetArraySize(rooms);
        if (n < 1 || n > ROOMS_MAX_SELECTED) {
            snprintf(err, cap, "Select 1 to %d rooms", ROOMS_MAX_SELECTED);
            goto done;
        }
        args[argc++] = "clean";
        int i = 0;
        cJSON_ArrayForEach(r, rooms) {
            long id;
            cJSON *times = get(r, "times");
            double t = cJSON_IsNumber(times) ? times->valuedouble : 1;
            if (!rooms_id(get(r, "room_id"), doc, &id) || t != floor(t) || t < 1 ||
                t > ROOMS_MAX_TIMES) {
                snprintf(err, cap, "Select existing rooms, cleaned 1 to %d times", ROOMS_MAX_TIMES);
                goto done;
            }
            snprintf(values[i], sizeof values[i], "%ld:%.0f", id, t);
            args[argc++] = values[i++];
        }
    }
    args[argc] = NULL;
    cJSON *baseline = clean ? status_json() : NULL;
    double dispatched_at = (double)time(NULL);
    /* Split/merge run prepare, edit and save in the helper (see rooms_edit). */
    int rc = clean ? run_process(args, NULL, 0) : run_process_timed(args, NULL, 0, 25);
    if (!clean && (rc == 3 || rc == 4)) {
        cJSON *op = cJSON_CreateObject();
        setstr(op, "action", action);
        setstr(op, "phase", rc == 3 ? "unchanged" : "unsaved");
        setstr(op, "map_id", str(doc, "map_id", ""));
        setnum(op, "dispatched_at", (double)time(NULL));
        setnum(op, "resolved_at", (double)time(NULL));
        cJSON_DeleteItemFromObjectCaseSensitive(state, "room_operation");
        cJSON_AddItemToObject(state, "room_operation", op);
        event("map", rc == 3 ? "Robot kept the rooms unchanged; nothing saved"
                             : "Rooms changed on the robot, but saving them was not confirmed");
        save_state();
        snprintf(err, cap, "%s",
                 rc == 3 ? (!strcmp(action, "room_split")
                                ? "The robot did not split the room. Draw the line across the "
                                  "whole room, from wall to wall"
                                : "The robot did not merge these rooms. Select two rooms that "
                                  "touch")
                         : "The rooms changed, but the robot did not confirm saving them. "
                           "Check the map before cleaning");
        goto done;
    }
    if (rc) {
        cJSON_Delete(baseline);
        snprintf(err, cap, "Rooms command failed or was refused; nothing confirmed");
        goto done;
    }
    if (clean) {
        cf_begin(action, baseline);
        cJSON_Delete(baseline);
        event("command", "Room cleaning dispatched; waiting for robot feedback");
    } else {
        cJSON *op = cJSON_CreateObject();
        setstr(op, "action", action);
        setstr(op, "phase", "waiting");
        setstr(op, "map_id", str(doc, "map_id", ""));
        setstr(op, "base_signature", str(doc, "signature", ""));
        setnum(op, "dispatched_at", dispatched_at);
        setnum(op, "waiting_since", (double)time(NULL));
        cJSON_DeleteItemFromObjectCaseSensitive(state, "room_operation");
        cJSON_AddItemToObject(state, "room_operation", op);
        event("map", "Room edit response received; waiting for updated room geometry");
        save_state();
    }
    ok = true;
done:
    cJSON_Delete(doc);
    return ok;
}
#endif

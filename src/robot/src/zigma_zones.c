#define _POSIX_C_SOURCE 200809L
#include "zigma_version.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <time.h>
#include <fcntl.h>
#include <sys/file.h>
#include "zigma_native_identity.h"
#include "mbedtls/sha256.h"
#include <sys/ipc.h>
#include <sys/msg.h>
#include "cJSON.h"

/* Exact running-image profiles. Queue receivers may be thread IDs. */
static int zones_profile_hash(const char *hash) {
    if (!strcmp(hash, "c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6"))
        return 5;
    if (!strcmp(hash, "2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034"))
        return 4;
    if (!strcmp(hash, "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c"))
        return 3;
    if (!strcmp(hash, "784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912"))
        return 2;
    if (!strcmp(hash, "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a") ||
        !strcmp(hash, "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c") ||
        !strcmp(hash, "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc"))
        return 1;
    return 0;
}

/* Exact reviewed images. Issue04 type16 dispatcher 0x76faa -> 0x77e20
 * replies with type17 at 0x77e60; physical validation remains pending. */
static bool zones_navigation_hash(const char *hash) {
    return !strcmp(hash, "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255") ||
           !strcmp(hash, "6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8") ||
           !strcmp(hash, "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664");
}

static bool zones_refresh_pair(const char *app, const char *nav) {
    if (!strcmp(app, "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc") ||
        !strcmp(nav, "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"))
        return !strcmp(app, "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc") &&
               !strcmp(nav, "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607");
    int profile = zones_profile_hash(app);
    if (profile == 5)
        return !strcmp(nav, "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade");
    if (profile == 4)
        return !strcmp(nav, "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6");
    return profile == 3
               ? !strcmp(nav, "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c")
               : (profile && zones_navigation_hash(nav));
}

#include "zigma_queue_identity.h"
#include "zigma_rooms_command.h"

/* Puron lacks forbidden_zone_info and its legacy parser truncates the cache
 * allocation/copy to 4*(count+1). Use the classified-quads protocol directly.
 * This route was verified with original navigation; the exact Puron image is
 * also enabled at the owner's request, pending user hardware feedback. No IPC reads. */
static void zones_native_message(cJSON *zones, unsigned char text[4096]) {
    uint32_t count = (uint32_t)cJSON_GetArraySize(zones), size = 8 + 36 * count;
    memset(text, 0, 4096);
    memcpy(text, &size, 4);
    memcpy(text + 4, &count, 4);
    for (uint32_t i = 0; i < count; i++) {
        cJSON *z = cJSON_GetArrayItem(zones, (int)i);
        uint32_t type =
            (!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(z, "can_clean")) ? 2u : 0u) |
            (!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(z, "can_mop")) ? 1u : 0u);
        memcpy(text + 8 + 36 * i, &type, 4);
        for (int j = 0; j < 4; j++) {
            float x =
                (float)cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(z, "x"), j)->valuedouble;
            float y = -(float)cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(z, "y"), j)
                           ->valuedouble;
            memcpy(text + 12 + 36 * i + 8 * j, &x, 4);
            memcpy(text + 16 + 36 * i + 8 * j, &y, 4);
        }
    }
}

/* RoboJet's JSON parser uses flat arrays and preserves walls when their keys
 * are absent. Native 0x1d4de uses 32 bytes/quad, 0x1d588 negates Y, and
 * 0x1d506 sends type6; the parser requests type16 readback at 0x1cd3e.
 * Never send classified 36-byte records to this navigation build. */
static char *zones_robojet_payload(cJSON *zones) {
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "ProtocolVersion", "1.0");
    cJSON_AddStringToObject(o, "cmd_origin", "app");
    cJSON *xs = cJSON_AddArrayToObject(o, "forbidden_zone_x"),
          *ys = cJSON_AddArrayToObject(o, "forbidden_zone_y"), *z;
    cJSON_ArrayForEach(z, zones) {
        if (!cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(z, "can_clean")) ||
            !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(z, "can_mop"))) {
            cJSON_Delete(o);
            return NULL;
        }
        for (int j = 0; j < 4; j++) {
            cJSON_AddItemToArray(
                xs, cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(z, "x"), j),
                                    1));
            cJSON_AddItemToArray(
                ys, cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(z, "y"), j),
                                    1));
        }
    }
    char *payload = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    return payload;
}

/* Optional walls are an explicit replacement set. Absence preserves native walls. */
static bool walls_valid_units(cJSON *walls, bool fractional) {
    if (!cJSON_IsArray(walls) || cJSON_GetArraySize(walls) > 12)
        return false;
    cJSON *w;
    cJSON_ArrayForEach(w, walls) {
        cJSON *x = cJSON_GetObjectItemCaseSensitive(w, "x"),
              *y = cJSON_GetObjectItemCaseSensitive(w, "y");
        if (!cJSON_IsObject(w) || cJSON_GetArraySize(w) != 2 || !cJSON_IsArray(x) ||
            !cJSON_IsArray(y) || cJSON_GetArraySize(x) != 2 || cJSON_GetArraySize(y) != 2)
            return false;
        for (int i = 0; i < 2; i++) {
            cJSON *a = cJSON_GetArrayItem(x, i), *b = cJSON_GetArrayItem(y, i);
            if (!cJSON_IsNumber(a) || !cJSON_IsNumber(b) || !isfinite(a->valuedouble) ||
                !isfinite(b->valuedouble) ||
                (!fractional && (floor(a->valuedouble) != a->valuedouble ||
                                 floor(b->valuedouble) != b->valuedouble)) ||
                fabs(a->valuedouble) > 20000 || fabs(b->valuedouble) > 20000)
                return false;
        }
        if (cJSON_Compare(cJSON_GetArrayItem(x, 0), cJSON_GetArrayItem(x, 1), 1) &&
            cJSON_Compare(cJSON_GetArrayItem(y, 0), cJSON_GetArrayItem(y, 1), 1))
            return false;
    }
    return true;
}

static bool walls_valid(cJSON *walls) {
    return walls_valid_units(walls, false);
}

static char *issue15_zone_payload(cJSON *zones, const char *payload) {
    char *base = zones_robojet_payload(zones);
    if (!base)
        return NULL;
    cJSON *request = cJSON_Parse(payload),
          *walls = cJSON_GetObjectItemCaseSensitive(request, "virtual_wall_info");
    if (!walls) {
        cJSON_Delete(request);
        return base;
    }
    if (!walls_valid(walls)) {
        free(base);
        cJSON_Delete(request);
        return NULL;
    }
    cJSON *o = cJSON_Parse(base);
    free(base);
    cJSON *xs = cJSON_AddArrayToObject(o, "laser_wall_line_x"),
          *ys = cJSON_AddArrayToObject(o, "laser_wall_line_y"), *w;
    cJSON_ArrayForEach(w, walls) for (int i = 0; i < 2; i++) {
        cJSON_AddItemToArray(
            xs,
            cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(w, "x"), i), 1));
        cJSON_AddItemToArray(
            ys,
            cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(w, "y"), i), 1));
    }
    char *out = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    cJSON_Delete(request);
    return out;
}

/* Issue04: the phone's own wall keys, Y negated by the app server. */
static char *issue04_wall_payload(cJSON *walls) {
    cJSON *o = cJSON_CreateObject(), *w;
    cJSON_AddStringToObject(o, "ProtocolVersion", "1.0");
    cJSON_AddStringToObject(o, "cmd_origin", "app");
    cJSON *xs = cJSON_AddArrayToObject(o, "laser_wall_line_x"),
          *ys = cJSON_AddArrayToObject(o, "laser_wall_line_y");
    cJSON_ArrayForEach(w, walls) for (int i = 0; i < 2; i++) {
        cJSON_AddItemToArray(
            xs,
            cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(w, "x"), i), 1));
        cJSON_AddItemToArray(
            ys,
            cJSON_Duplicate(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(w, "y"), i), 1));
    }
    char *out = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    return out;
}

/* X-Style: app encoders 0x1cbb4/0x1cea0, navigation handlers 0x71240/
 * 0x710de. Unclassified float records, in 5cm units, with native Y inverted.
 * Bypass the app JSON writer: it changes its cache before navigation replies.
 * Match send_msg_to_hoslam_app 0x19aec: all sends use 4096 zero-padded bytes.
 * Type16 requests a real configuration reply; never consume the native queue. */
static size_t xstyle_zone_message(cJSON *items, int vertices, unsigned char text[4096]) {
    uint32_t count = (uint32_t)cJSON_GetArraySize(items), size = 8 + 8 * vertices * count;
    memset(text, 0, 4096);
    memcpy(text, &size, 4);
    memcpy(text + 4, &count, 4);
    for (uint32_t i = 0; i < count; i++)
        for (int j = 0; j < vertices; j++) {
            cJSON *item = cJSON_GetArrayItem(items, i);
            float x = (float)cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(item, "x"), j)
                          ->valuedouble;
            float y = -(float)cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(item, "y"), j)
                           ->valuedouble;
            memcpy(text + 8 + 8 * (vertices * i + j), &x, 4);
            memcpy(text + 12 + 8 * (vertices * i + j), &y, 4);
        }
    return size;
}

static int xstyle_zones_send(int q, cJSON *zones, const char *payload) {
    cJSON *request = cJSON_Parse(payload),
          *walls = cJSON_GetObjectItemCaseSensitive(request, "virtual_wall_info"), *z;
    if (!request || q < 0 || (walls && !walls_valid_units(walls, true))) {
        cJSON_Delete(request);
        return 1;
    }
    cJSON_ArrayForEach(
        z, zones) if (!cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(z, "can_clean")) ||
                      !cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(z, "can_mop"))) {
        cJSON_Delete(request);
        return 1;
    }

    struct {
        long type;
        unsigned char text[4096];
    } message = {0, {0}};

    int rc = 0, sent = 0;
    for (int kind = 0; kind < 2; kind++) {
        if (!kind && !walls)
            continue;
        message.type = kind ? 6 : 5;
        xstyle_zone_message(kind ? zones : walls, kind ? 4 : 2, message.text);
        if (msgsnd(q, &message, sizeof message.text, IPC_NOWAIT)) {
            perror(sent ? "Partial zone update dispatched" : "Zones not dispatched");
            rc = 1;
            break;
        }
        sent++;
    }
    if (sent) {
        message.type = 16;
        memset(message.text, 0, sizeof message.text);
        if (msgsnd(q, &message, sizeof message.text, IPC_NOWAIT)) {
            perror("Zone update sent but configuration readback not requested");
            rc = 1;
        }
    }
    cJSON_Delete(request);
    return rc;
}

static int zones_send(int profile, int q, cJSON *zones, const char *payload) {
    if (profile == 5)
        return xstyle_zones_send(q, zones, payload);
    if (profile != 1 && profile != 2 && profile != 3 && profile != 4)
        return 1;

    struct {
        long type;
        unsigned char text[4096];
    } message = {1, {0}};

    if (profile == 2) {
        message.type = 6;
        zones_native_message(zones, message.text);
    } else if (profile == 3 || profile == 4) {
        char *legacy =
            profile == 4 ? issue15_zone_payload(zones, payload) : zones_robojet_payload(zones);
        if (!legacy)
            return 1;
        size_t n = strlen(legacy);
        if (n >= sizeof message.text) {
            free(legacy);
            return 1;
        }
        memcpy(message.text, legacy, n);
        free(legacy);
    } else
        memcpy(message.text, payload, strlen(payload));
    if (q < 0 || msgsnd(q, &message, sizeof(message.text), IPC_NOWAIT)) {
        perror("Zones not dispatched");
        return 1;
    }

    if (profile == 2) {
        /* Same one-shot configuration readback as Puron handler at 0x20c7a.
         * Original navigation type16 replies with type17; no periodic polling. */
        memset(message.text, 0, sizeof message.text);
        message.type = 16;
        if (msgsnd(q, &message, sizeof(message.text), IPC_NOWAIT)) {
            perror("Zones sent but configuration readback not requested");
            return 1;
        }
    }
    return 0;
}

/* Read configuration once at startup. Type16 never replaces zones; original
 * navigation replies with type17, which initializes the native app cache. */
static int zones_refresh_cache(void) {
    key_t ak = ftok("/", 1), nk = ftok("/", 14);
    if (ak == (key_t)-1 || nk == (key_t)-1)
        return 1;
    int aq = msgget(ak, 0), nq = msgget(nk, 0);
    char app[65], nav[65];
    if (aq < 0 || nq < 0 ||
        !zones_receiver_hash(aq, "/root/app_server/wifi_app_server_grit", app) ||
        !zones_profile_hash(app) || !zones_receiver_hash(nq, "/root/hoslam/demo_rplidar", nav) ||
        !zones_refresh_pair(app, nav))
        return 1;

    struct {
        long type;
        unsigned char text[4096];
    } message = {16, {0}};

    if (msgsnd(nq, &message, sizeof message.text, IPC_NOWAIT)) {
        perror("Configuration read not dispatched");
        return 1;
    }
    return 0;
}

/* zigma-core is the sole consumer of the vendor's map SHM. It publishes only
 * correlated room responses in an atomic file. A successful msgsnd by itself
 * says nothing about whether the app server accepted or completed an edit. */
#ifndef ROOMS_RESPONSE_PATH
#define ROOMS_RESPONSE_PATH "/tmp/zigma-core/room-response.json"
#endif
static bool rooms_response(const char *file, const char *id, const char *expected, int *result) {
    FILE *f = fopen(file, "rb");
    if (!f)
        return false;
    char raw[4096];
    size_t n = fread(raw, 1, sizeof raw - 1, f);
    bool complete = !ferror(f) && feof(f);
    fclose(f);
    if (!complete)
        return false;
    raw[n] = 0;
    cJSON *o = cJSON_Parse(raw);
    cJSON *got_id = cJSON_GetObjectItemCaseSensitive(o, "zigma_request_id"),
          *cmd = cJSON_GetObjectItemCaseSensitive(o, "cmd"),
          *code = cJSON_GetObjectItemCaseSensitive(o, "result_code");
    bool matched = cJSON_IsString(got_id) && !strcmp(got_id->valuestring, id) &&
                   cJSON_IsString(cmd) && !strcmp(cmd->valuestring, expected) &&
                   cJSON_IsNumber(code) && isfinite(code->valuedouble) &&
                   floor(code->valuedouble) == code->valuedouble &&
                   fabs(code->valuedouble) <= 100000;
    if (matched)
        *result = code->valueint;
    cJSON_Delete(o);
    return matched;
}

static bool rooms_request(int aq, const char *text, const char *expected, unsigned sequence,
                          int timeout_ms, int *result) {
    struct {
        long type;
        char text[4096];
    } request = {11, {0}};
    struct timespec start, now;
    if (clock_gettime(CLOCK_MONOTONIC, &start))
        return false;
    char id[80];
    snprintf(id, sizeof id, "%ld-%ld-%d-%u", (long)start.tv_sec, start.tv_nsec,
             (int)getpid(), sequence);
    cJSON *body = cJSON_Parse(text), *extend = cJSON_GetObjectItemCaseSensitive(body, "extend");
    if (!cJSON_IsObject(body) || !cJSON_IsObject(extend) ||
        !cJSON_AddStringToObject(extend, "zigma_request_id", id)) {
        cJSON_Delete(body);
        return false;
    }
    char *wire = cJSON_PrintUnformatted(body);
    cJSON_Delete(body);
    if (!wire || strlen(wire) >= sizeof request.text) {
        free(wire);
        return false;
    }
    memcpy(request.text, wire, strlen(wire));
    free(wire);
    if (msgsnd(aq, &request, sizeof request.text, IPC_NOWAIT))
        return false;
    do {
        if (rooms_response(ROOMS_RESPONSE_PATH, id, expected, result))
            return true;
        nanosleep(&(struct timespec){0, 20000000}, NULL);
        if (clock_gettime(CLOCK_MONOTONIC, &now))
            return false;
    } while ((now.tv_sec - start.tv_sec) * 1000 +
                 (now.tv_nsec - start.tv_nsec) / 1000000 < timeout_ms);
    return false;
}

/* A docked hoslam edits rooms in a stashed list that only 0x2d (req_zone_info)
 * fills from the saved map, and keeps the edit only after 0x2e (save_zone_info)
 * writes it back with Relocation_SetRoomInfoToBackups. Same order as the vendor
 * app. save_zone_info with empty data sends the cached list unchanged and skips
 * the per-room parser (which dereferences a missing cliff_enable).
 * Exit: 0 edit and save acknowledged, 3 edit rejected, 4 save unconfirmed. */
static int rooms_edit(int aq, const char *text) {
    int result = 0;
    if (!rooms_request(aq, ROOMS_EDIT_REQUEST, "zone_info_rsp", 1, 3000, &result) || result) {
        fprintf(stderr, "Robot did not accept the room list request\n");
        return 1;
    }
    const char *reply = strstr(text, "\"zone_split\"") ? "zone_split_rsp" : "zone_merge_rsp";
    if (!rooms_request(aq, text, reply, 2, 12000, &result)) {
        fprintf(stderr, "Robot did not answer the room change\n");
        return 1;
    }
    if (result) {
        fprintf(stderr, "Robot refused the room change: %d\n", result);
        return 3;
    }
    if (!rooms_request(aq, ROOMS_SAVE_REQUEST, "zone_save_rsp", 3, 5000, &result) || result) {
        fprintf(stderr, "Rooms changed but saving them was not confirmed: %d\n", result);
        return 4;
    }
    puts("Room edit response received; waiting for updated room geometry");
    return 0;
}

/* Room commands go only to the exact app-server/hoslam pair whose room code was
 * reviewed; any other build refuses without sending. */
static int rooms_main(int argc, char **argv) {
    bool dry = argc > 0 && !strcmp(argv[0], "--dry-run");

    struct {
        long type;
        char text[4096];
    } message = {0, {0}};

    if (rooms_message(argc - dry, argv + dry, &message.type, message.text, sizeof message.text))
        return 2;
    if (dry) {
        printf("%ld %s\n", message.type, message.text);
        return 0;
    }
    key_t ak = ftok("/", 1), nk = ftok("/", 14);
    int aq = ak == (key_t)-1 ? -1 : msgget(ak, 0), nq = nk == (key_t)-1 ? -1 : msgget(nk, 0);
    char app[65], nav[65];
    if (aq < 0 || !zones_receiver_hash(aq, "/root/app_server/wifi_app_server_grit", app) ||
        strcmp(app, ROOMS_APP_SHA256)) {
        fprintf(stderr, "Unsupported app-server identity; rooms command not dispatched\n");
        return 1;
    }
    if (nq < 0 || !zones_receiver_hash(nq, "/root/hoslam/demo_rplidar", nav) ||
        strcmp(nav, ROOMS_NAV_SHA256)) {
        fprintf(stderr, "Unsupported navigation identity; rooms command not dispatched\n");
        return 1;
    }
    if (message.type == 11) {
        int lock = open("/tmp/zigma-core/room-command.lock", O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) {
            if (lock >= 0)
                close(lock);
            fprintf(stderr, "Another room edit is in progress or local core is unavailable\n");
            return 1;
        }
        int rc = rooms_edit(aq, message.text);
        close(lock);
        return rc;
    }
    if (msgsnd(aq, &message, sizeof message.text, IPC_NOWAIT)) {
        perror("Rooms command not dispatched");
        return 1;
    }
    return 0;
}

/* An explicit JSON argument; never a shell command or an IPC consumer. */
int main(int argc, char **argv) {
    if (zigma_version_only(argc, argv, "zigma-zones-arm"))
        return 0;
    if (argc >= 2 && !strcmp(argv[1], "--rooms"))
        return rooms_main(argc - 2, argv + 2);
    if (argc == 2 && !strcmp(argv[1], "--refresh-cache"))
        return zones_refresh_cache();
    int dry = argc == 3 && !strcmp(argv[1], "--dry-run");
    if (argc != (dry ? 3 : 2))
        return 2;
    const char *end;
    cJSON *o = cJSON_ParseWithOpts(argv[dry ? 2 : 1], &end, 1);
    if (!o)
        return 2;
    cJSON *zones = cJSON_GetObjectItemCaseSensitive(o, "forbidden_zone_info");
    int valid = cJSON_IsObject(o) && (cJSON_GetArraySize(o) == 3 || cJSON_GetArraySize(o) == 4) &&
                cJSON_IsArray(zones) && cJSON_GetArraySize(zones) <= 12;
    cJSON *version = cJSON_GetObjectItemCaseSensitive(o, "ProtocolVersion"),
          *origin = cJSON_GetObjectItemCaseSensitive(o, "cmd_origin");
    valid = valid && cJSON_IsString(version) && !strcmp(version->valuestring, "1.0") &&
            cJSON_IsString(origin) && !strcmp(origin->valuestring, "app");
    cJSON *z;
    cJSON_ArrayForEach(z, zones) {
        cJSON *x = cJSON_GetObjectItemCaseSensitive(z, "x"),
              *y = cJSON_GetObjectItemCaseSensitive(z, "y");
        valid = valid && cJSON_IsObject(z) && cJSON_GetArraySize(z) == 4 && cJSON_IsArray(x) &&
                cJSON_IsArray(y) && cJSON_GetArraySize(x) == 4 && cJSON_GetArraySize(y) == 4 &&
                cJSON_IsBool(cJSON_GetObjectItemCaseSensitive(z, "can_clean")) &&
                cJSON_IsBool(cJSON_GetObjectItemCaseSensitive(z, "can_mop"));
        for (int i = 0; i < 4; i++) {
            cJSON *a = cJSON_GetArrayItem(x, i), *b = cJSON_GetArrayItem(y, i);
            if (!cJSON_IsNumber(a) || !cJSON_IsNumber(b) || !isfinite(a->valuedouble) ||
                !isfinite(b->valuedouble) || fabs(a->valuedouble) > 20000 ||
                fabs(b->valuedouble) > 20000)
                valid = 0;
        }
    }
    cJSON *walls = cJSON_GetObjectItemCaseSensitive(o, "virtual_wall_info");
    valid = valid && (walls ? cJSON_GetArraySize(o) == 4 && walls_valid_units(walls, true)
                            : cJSON_GetArraySize(o) == 3);
    char *payload = valid ? cJSON_PrintUnformatted(o) : NULL;
    if (!payload || strlen(payload) >= 4096) {
        cJSON_Delete(o);
        free(payload);
        return 2;
    }
    if (dry) {
        puts(payload);
        cJSON_Delete(o);
        free(payload);
        return 0;
    }
    key_t key = ftok("/", 1);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    char hash[65];
    int profile = q >= 0 && zones_receiver_hash(q, "/root/app_server/wifi_app_server_grit", hash)
                      ? zones_profile_hash(hash)
                      : 0;
    if (!profile) {
        fprintf(stderr, "Unsupported app-server identity; zones not dispatched\n");
        cJSON_Delete(o);
        free(payload);
        return 1;
    }
    if (profile != 5) {
        bool integral = true;
        for (int k = 0; k < 2; k++) {
            cJSON *item;
            cJSON_ArrayForEach(item, (k ? walls : zones)) for (int axis = 0; axis < 2; axis++) {
                cJSON *v;
                cJSON_ArrayForEach(v, cJSON_GetObjectItemCaseSensitive(
                                          item, axis ? "y" : "x")) if (floor(v->valuedouble) !=
                                                                       v->valuedouble) integral =
                    false;
            }
        }
        if (!integral) {
            fprintf(stderr, "This adapter requires integer grid coordinates\n");
            cJSON_Delete(o);
            free(payload);
            return 2;
        }
    }
    bool issue04_walls = walls && profile == 1 && !strcmp(hash, ROOMS_APP_SHA256);
    if (walls && profile != 4 && profile != 5 && !issue04_walls) {
        fprintf(stderr, "This adapter has no virtual-wall message format\n");
        cJSON_Delete(o);
        free(payload);
        return 1;
    }
    if (profile == 2 || profile == 3 || profile == 4 || profile == 5) {
        key = ftok("/", 14);
        q = key == (key_t)-1 ? -1 : msgget(key, 0);
        int nq = q;
        if (nq < 0 || !zones_receiver_hash(nq, "/root/hoslam/demo_rplidar", hash) ||
            (profile == 5
                 ? strcmp(hash,
                          "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade") != 0
             : profile == 4
                 ? strcmp(hash,
                          "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6") != 0
             : profile == 3
                 ? strcmp(hash,
                          "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c") != 0
                 : !zones_navigation_hash(hash))) {
            fprintf(stderr, "Unsupported navigation identity; zones not dispatched\n");
            cJSON_Delete(o);
            free(payload);
            return 1;
        }
    }
    if (issue04_walls) {
        /* Issue04 parse_work_status 0x1fb84: walls-only keys send hoslam type 5
         * (replace live lines) then type 16; forbidden zones stay untouched. */
        char nav[65];
        key = ftok("/", 14);
        int nq = key == (key_t)-1 ? -1 : msgget(key, 0);
        char *walls_only = issue04_wall_payload(walls);
        if (nq < 0 || !zones_receiver_hash(nq, "/root/hoslam/demo_rplidar", nav) ||
            strcmp(nav, ROOMS_NAV_SHA256) || !walls_only || strlen(walls_only) >= 4096) {
            fprintf(stderr, "Unsupported navigation identity; walls not dispatched\n");
            free(walls_only);
            cJSON_Delete(o);
            free(payload);
            return 1;
        }
        free(payload);
        payload = walls_only;
    }
    if (profile == 3 || profile == 4) {
        key = ftok("/", 1);
        q = key == (key_t)-1 ? -1 : msgget(key, 0);
        if (q < 0 || !zones_receiver_hash(q, "/root/app_server/wifi_app_server_grit", hash) ||
            zones_profile_hash(hash) != profile) {
            cJSON_Delete(o);
            free(payload);
            return 1;
        }
    }
    int rc = zones_send(profile, q, zones, payload);
    cJSON_Delete(o);
    free(payload);
    return rc;
}

#ifndef ZIGMA_ROOMS_COMMAND_H
#define ZIGMA_ROOMS_COMMAND_H
/* Room segmentation commands. Only for the exact reviewed pair:
 * wifi_app_server_grit 8084000b…516c (parse_zone_cmd @0x20458, mtype 11) and
 * hoslam demo_rplidar 1b2751ef…e664 (RoomCleaning_split_room 0x123fb4).
 * zone_split -> hoslam 0x24, zone_merge -> hoslam 0x25; selected_zone in
 * mtype 1 (parse_work_status) -> hoslam 0x40.
 * Room units are grid cells x10 from MapOrigin: the app server multiplies by
 * 0.05/10 into metres and negates y, the inverse of room_point_x/y output. */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROOMS_APP_SHA256 "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c"
#define ROOMS_NAV_SHA256 "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"
#define ROOMS_OPERATION_SLOT 0x4a27cL
#define ROOMS_EDIT_REQUEST                                                                         \
    "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"req_zone_info\",\"data\":[],\"extend\":{}}"
#define ROOMS_EDIT_COUNT 0x4ab9cL
#define ROOMS_SAVE_REQUEST                                                                         \
    "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"save_zone_info\",\"data\":[],\"extend\":{}}"
#define ROOMS_MAX_ID 255
#define ROOMS_MAX_SELECTED 16
#define ROOMS_MAX_TIMES 3
#define ROOMS_MAX_UNITS 200000

/* The agent needs only the limits above; the encoder lives in zigma-zones-arm. */
#ifndef ZIGMA_ROOMS_LIMITS_ONLY

static bool rooms_int(const char *s, long lo, long hi, long *out) {
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (!*s || *end || errno || v < lo || v > hi)
        return false;
    *out = v;
    return true;
}

/* argv: OP ARGS…  split ID X1 Y1 X2 Y2 | merge A B | clean ID:TIMES…
 * Builds the complete factory JSON; returns 0, or 2 for invalid input. */
static int rooms_message(int argc, char **argv, long *type, char *text, size_t cap) {
    if (argc < 1)
        return 2;
    const char *op = argv[0];
    long v[5];
    int n = 0;
    if (!strcmp(op, "split")) {
        if (argc != 6 || !rooms_int(argv[1], 0, ROOMS_MAX_ID, &v[0]))
            return 2;
        for (int i = 1; i < 5; i++)
            if (!rooms_int(argv[i + 1], -ROOMS_MAX_UNITS, ROOMS_MAX_UNITS, &v[i]))
                return 2;
        if (v[1] == v[3] && v[2] == v[4])
            return 2;
        *type = 11;
        n = snprintf(
            text, cap,
            "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"zone_split\",\"data\":[{\"room_id\":%ld,"
            "\"split_line_x\":[%ld,%ld],\"split_line_y\":[%ld,%ld]}],\"extend\":{}}",
            v[0], v[1], v[3], v[2], v[4]);
    } else if (!strcmp(op, "merge")) {
        if (argc != 3 || !rooms_int(argv[1], 0, ROOMS_MAX_ID, &v[0]) ||
            !rooms_int(argv[2], 0, ROOMS_MAX_ID, &v[1]) || v[0] == v[1])
            return 2;
        *type = 11;
        n = snprintf(text, cap,
                     "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"zone_merge\",\"data\":[{"
                     "\"merge_room_ids\":[%ld,%ld]}],\"extend\":{}}",
                     v[0], v[1]);
    } else if (!strcmp(op, "clean")) {
        int count = argc - 1;
        long ids[ROOMS_MAX_SELECTED];
        if (count < 1 || count > ROOMS_MAX_SELECTED)
            return 2;
        *type = 1;
        n = snprintf(text, cap, "{\"ProtocolVersion\":\"1.0\",\"selected_zone\":[");
        for (int i = 0; i < count && n > 0 && (size_t)n < cap; i++) {
            char item[32];
            long times;
            char *colon = strchr(argv[i + 1], ':');
            if (!colon || (size_t)(colon - argv[i + 1]) >= sizeof item)
                return 2;
            memcpy(item, argv[i + 1], (size_t)(colon - argv[i + 1]));
            item[colon - argv[i + 1]] = 0;
            if (!rooms_int(item, 0, ROOMS_MAX_ID, &ids[i]) ||
                !rooms_int(colon + 1, 1, ROOMS_MAX_TIMES, &times))
                return 2;
            for (int j = 0; j < i; j++)
                if (ids[j] == ids[i])
                    return 2;
            n += snprintf(text + n, cap - (size_t)n, "%s{\"room_id\":%ld,\"times\":%ld}",
                          i ? "," : "", ids[i], times);
        }
        if (n > 0 && (size_t)n < cap)
            n += snprintf(text + n, cap - (size_t)n, "],\"cmd_origin\":\"app\"}");
    } else
        return 2;
    return n > 0 && (size_t)n < cap ? 0 : 2;
}
#endif
#endif

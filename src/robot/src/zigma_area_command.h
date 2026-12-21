#ifndef ZIGMA_AREA_COMMAND_H
#define ZIGMA_AREA_COMMAND_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include "zigma_queue_identity.h"
#include "zigma_app_profile.h"

/* Shared rectangle protocol; coordinates are native control-grid units.
 * wifi_app_server_grit reads planning_rect_x/planning_rect_y as 4*N corner
 * lists (N rectangles, corners min/min, min/max, max/max, max/min) and forwards
 * N rectangles to navigation in one message, so several areas are one session. */
#define ZIGMA_AREA_MAX 5

/* App-server builds whose planning_rect parser was disassembled and confirmed
 * to loop over N rectangles. Other builds keep the single-rectangle contract. */
static int multi_area_verified(const char *hash) {
    return !strcmp(hash, "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a") ||
           !strcmp(hash, "784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912") ||
           !strcmp(hash, "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c") ||
           !strcmp(hash, "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c") ||
           !strcmp(hash, "2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034") ||
           !strcmp(hash, "c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6") ||
           !strcmp(hash, "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc");
}

static int area_commands(const long *p, int rects, bool dry) {
    if (rects < 1 || rects > ZIGMA_AREA_MAX)
        return 2;
    for (int i = 0; i < 4 * rects; i++)
        if (p[i] < -20000 || p[i] > 20000)
            return 2;
    for (int r = 0; r < rects; r++)
        if (p[4 * r] >= p[4 * r + 2] || p[4 * r + 1] >= p[4 * r + 3])
            return 2;

    struct {
        long type;
        char text[4096];
    } message = {1, {0}};

    char xs[1024] = "", ys[1024] = "";
    size_t xl = 0, yl = 0;
    for (int r = 0; r < rects; r++) {
        const long *q = p + 4 * r;
        xl += snprintf(xs + xl, sizeof(xs) - xl, "%s%ld,%ld,%ld,%ld", r ? "," : "", q[0], q[0],
                       q[2], q[2]);
        yl += snprintf(ys + yl, sizeof(ys) - yl, "%s%ld,%ld,%ld,%ld", r ? "," : "", q[1], q[3],
                       q[3], q[1]);
    }
    snprintf(message.text, sizeof(message.text),
             "{\"ProtocolVersion\":\"1.0\",\"WorkStatus\":\"PlanningRect\",\"planning_rect_x\":[%s]"
             ",\"planning_rect_y\":[%s],\"cmd_origin\":\"app\"}",
             xs, ys);
    if (dry) {
        puts(message.text);
        return 0;
    }
    key_t key = ftok("/", 1);
    int q = key == (key_t)-1 ? -1 : msgget(key, 0);
    char hash[65];
    if (q < 0 || !zones_receiver_hash(q, "/root/app_server/wifi_app_server_grit", hash) ||
        !zigma_app_profile_hash(hash)) {
        fprintf(stderr, "Unsupported area receiver identity\n");
        return 1;
    }
    if (rects > 1 && !multi_area_verified(hash)) {
        fprintf(stderr, "Multiple areas are not verified for this app server build\n");
        return 1;
    }
    if (!strcmp(hash, "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c")) {
        key_t nk = ftok("/", 14);
        int nq = nk == (key_t)-1 ? -1 : msgget(nk, 0);
        if (nq < 0 || !zones_receiver_hash(nq, "/root/hoslam/demo_rplidar", hash) ||
            strcmp(hash, "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c")) {
            fprintf(stderr, "Unsupported RoboJet navigation identity\n");
            return 1;
        }
    }
    if (q < 0 || msgsnd(q, &message, sizeof(message.text), IPC_NOWAIT)) {
        perror("Local area command not dispatched");
        return 1;
    }
    return 0;
}

static inline int area_command(const long p[4], bool dry) {
    return area_commands(p, 1, dry);
}
#endif

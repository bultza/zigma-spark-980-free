#ifndef ZIGMA_AREA_COMMAND_H
#define ZIGMA_AREA_COMMAND_H
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include "zigma_queue_identity.h"
#include "zigma_app_profile.h"

/* Shared rectangle protocol; coordinates are native control-grid units. */
static int area_command(const long p[4], bool dry) {
    for (int i = 0; i < 4; i++)
        if (p[i] < -20000 || p[i] > 20000)
            return 2;
    if (p[0] >= p[2] || p[1] >= p[3])
        return 2;

    struct {
        long type;
        char text[4096];
    } message = {1, {0}};

    snprintf(message.text, sizeof(message.text),
             "{\"ProtocolVersion\":\"1.0\",\"WorkStatus\":\"PlanningRect\",\"planning_rect_x\":[%"
             "ld,%ld,%ld,%ld],\"planning_rect_y\":[%ld,%ld,%ld,%ld],\"cmd_origin\":\"app\"}",
             p[0], p[0], p[2], p[2], p[1], p[3], p[3], p[1]);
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
#endif

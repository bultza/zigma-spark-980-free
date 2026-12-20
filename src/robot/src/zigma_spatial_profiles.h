#ifndef ZIGMA_SPATIAL_PROFILES_H
#define ZIGMA_SPATIAL_PROFILES_H

#include <stdbool.h>
#include <string.h>

/* Reviewed Zigma app/navigation pairs sharing the room and wall JSON IPC
 * contract. Match both running executables; a model name alone is not enough. */
#define ZIGMA_ORIGINAL_APP_SHA "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a"
#define ZIGMA_ORIGINAL_NAV_SHA "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255"
#define ZIGMA_ISSUE04_APP_SHA "8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c"
#define ZIGMA_ISSUE04_NAV_SHA "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"
#define ZIGMA_UART_APP_SHA "ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc"
#define ZIGMA_UART_NAV_SHA "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"
#define ROOM_PURON_APP_SHA "784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912"
#define ROOM_PURON_NAV_SHA "6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8"
#define ROOM_ROBOJET_APP_SHA "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c"
#define ROOM_ROBOJET_NAV_SHA "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c"
#define ROOM_XSTYLE_APP_SHA "c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6"
#define ROOM_XSTYLE_NAV_SHA "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade"

static inline bool zigma_spatial_pair_hashes(const char *app, const char *nav) {
    return (!strcmp(app, ZIGMA_ORIGINAL_APP_SHA) && !strcmp(nav, ZIGMA_ORIGINAL_NAV_SHA)) ||
           (!strcmp(app, ZIGMA_ISSUE04_APP_SHA) && !strcmp(nav, ZIGMA_ISSUE04_NAV_SHA)) ||
           (!strcmp(app, ZIGMA_UART_APP_SHA) && !strcmp(nav, ZIGMA_UART_NAV_SHA));
}

static inline bool zigma_spatial_app_hash(const char *app) {
    return !strcmp(app, ZIGMA_ORIGINAL_APP_SHA) || !strcmp(app, ZIGMA_ISSUE04_APP_SHA) ||
           !strcmp(app, ZIGMA_UART_APP_SHA);
}

static inline bool zigma_spatial_pair_profiles(const char *app, const char *nav) {
    return (!strcmp(app, "zigma") && !strcmp(nav, "zigma")) ||
           (!strcmp(app, "zigma-issue04") && !strcmp(nav, "zigma-issue04")) ||
           (!strcmp(app, "zigma-uart-20261212") && !strcmp(nav, "zigma-uart-20261212"));
}

static inline bool zigma_spatial_app_profile(const char *app) {
    return !strcmp(app, "zigma") || !strcmp(app, "zigma-issue04") ||
           !strcmp(app, "zigma-uart-20261212");
}

/* Rooms use app mtype 11 on these native app/navigation pairs. The app turns
 * split, merge and save JSON into its own navigation opcodes; walls retain
 * their separate, narrower profile selection above. */
static inline bool zigma_room_pair_hashes(const char *app, const char *nav) {
    return zigma_spatial_pair_hashes(app, nav) ||
           (!strcmp(app, ROOM_PURON_APP_SHA) && !strcmp(nav, ROOM_PURON_NAV_SHA)) ||
           (!strcmp(app, ROOM_ROBOJET_APP_SHA) && !strcmp(nav, ROOM_ROBOJET_NAV_SHA)) ||
           (!strcmp(app, ROOM_XSTYLE_APP_SHA) && !strcmp(nav, ROOM_XSTYLE_NAV_SHA));
}

static inline bool zigma_room_app_hash(const char *app) {
    return zigma_spatial_app_hash(app) || !strcmp(app, ROOM_PURON_APP_SHA) ||
           !strcmp(app, ROOM_ROBOJET_APP_SHA) || !strcmp(app, ROOM_XSTYLE_APP_SHA);
}

static inline bool zigma_room_pair_profiles(const char *app, const char *nav) {
    return zigma_spatial_pair_profiles(app, nav) ||
           (!strcmp(app, "puron") && !strcmp(nav, "puron")) ||
           (!strcmp(app, "robojet-issue08") && !strcmp(nav, "robojet-issue08-map-only")) ||
           (!strcmp(app, "robojet-x-style-issue16") &&
            !strcmp(nav, "robojet-x-style-issue16-telemetry-only"));
}

#endif

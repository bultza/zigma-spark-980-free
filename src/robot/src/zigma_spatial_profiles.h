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

#endif

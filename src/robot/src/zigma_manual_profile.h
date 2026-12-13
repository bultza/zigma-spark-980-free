#ifndef ZIGMA_MANUAL_PROFILE_H
#define ZIGMA_MANUAL_PROFILE_H
#include <stdbool.h>
#include <stdint.h>

/* Per-firmware constants for the native manual-control exit. Every address is
 * for one exact, non-PIE executable pair; a hash mismatch disables manual control.
 *
 * Navigation event queue: {u32 first, u32 end, u32 write, u32 read, u16 capacity,
 * u8 element_size}, ten 5-byte {u8 event, u32 param} slots. Event 0x14 is a
 * joystick key (it enters mode 7 and calls joy_event); event 0x1b pauses (mode 26).
 * Joystick block: s16 desired[2], s16 previous[2], u8 active, u8 last_key. */
struct manual_profile {
    const char *app_profile, *nav_sha256;
    uint32_t app_timer;                        /* remote-control timer active word, 0 = off */
    uint32_t nav_queue, nav_slots;             /* queue header and first slot */
    uint32_t nav_mode, nav_joy;                /* current hoslam mode word, joystick block */
    uint32_t queue_code_start, queue_code_end; /* PCs that touch the queue */
    unsigned char key_min, key_max;            /* joystick keys accepted while manual */
    unsigned char release_key;                 /* key joy_event maps to neutral wheels */
    uint32_t idle_modes[2];                    /* navigation modes allowed at entry/exit */
    uint32_t standby[2];                       /* app work states shown as Standby */
    /* Mode 7 can precede the joystick loop (issue04 clean_start(7) runs undock
     * and relocation before tangent_follow sets active); exit must not wait. */
    bool release_inactive;
};

static const struct manual_profile manual_profiles[] = {
    /* Caccamora original: prototype release/pause exit verified physically. */
    {"zigma",
     "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255",
     0x48c08,
     0x4a9004,
     0x4a9130,
     0x4a8c48,
     0x4a9668,
     0x1bc580,
     0x1bc800,
     0x9d,
     0xa1,
     0xa1,
     {0, 26},
     {2, 2},
     false},
    /* Russian issue04 original (zigma-spark-980-rev-eng decompile, 1b2751ef...):
     * app g_remote_control_active 0x49a28 (0x21c before g_sysinfo_state, as on
     * Zigma); "hoslam event" queue 0x4d18dc initialised by 0x1d0020 with slots
     * 0x4d1a08; current mode 0x4d1518 (0x4d151c/0x4d1520 are its history,
     * hoslam_set_mode 0x1c8420); joystick block 0x4d1f40 (joy_event 0x1d3dec,
     * tangent_follow 0x1d400c). Queue wrappers/ring 0x1cff2c..0x1d01fc.
     * joy_event drives on 0x9e..0xa1, so 0xa1 is NOT neutral here: release
     * uses 0xa2, which falls through to zero wheels. Idle mode is 1
     * (enter_idle_mode 0x1c86a8); 2 is on-dock. App states 1 and 2 are Standby.
     * Offline analysis only: physical validation pending. */
    {"zigma-issue04",
     "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664",
     0x49a28,
     0x4d18dc,
     0x4d1a08,
     0x4d1518,
     0x4d1f40,
     0x1cff2c,
     0x1d01fc,
     0x9d,
     0xa2,
     0xa2,
     {1, 26},
     {1, 2},
     true},
    /* UART: timer 0x17e80, queue init 0x20a924, mode setter 0x202038,
     * joy_event 0x20f04c. Key 0xa2 takes the zero-wheel branch. */
    {"zigma-uart-20261212",
     "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607",
     0x49770,
     0x52ef88,
     0x52f0b4,
     0x52eba8,
     0x52fbc8,
     0x20a814,
     0x20ab00,
     0x9d,
     0xa2,
     0xa2,
     {1, 26},
     {1, 2},
     true}};

/* Tests and the default use Zigma; manual_native_profile selects the match. */
static const struct manual_profile *manual_fw = &manual_profiles[0];

static inline bool manual_idle_mode(uint32_t mode) {
    return mode == manual_fw->idle_modes[0] || mode == manual_fw->idle_modes[1];
}

static inline bool manual_standby(uint32_t state) {
    return state == manual_fw->standby[0] || state == manual_fw->standby[1];
}
#endif

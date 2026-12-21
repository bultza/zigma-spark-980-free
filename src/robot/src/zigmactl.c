#define _POSIX_C_SOURCE 200809L
#include "zigma_version.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/wait.h>

#define COMMAND_QUEUE_PROJECT 14

struct zigma_msg {
    long mtype;
    unsigned char data[4096];
};

/* Lookup only: never create a queue or send a frame during diagnostics. */
static int command_queue(key_t *resolved) {
    key_t key = ftok("/", COMMAND_QUEUE_PROJECT);
    if (key == (key_t)-1) {
        perror("ftok");
        return -1;
    }
    if (resolved)
        *resolved = key;
    int qid = msgget(key, 0);
    if (qid < 0)
        perror("msgget");
    return qid;
}

static int check_control(void) {
    key_t key;
    int qid = command_queue(&key);
    if (qid < 0)
        return 1;
    printf("Control queue ready: key=0x%08x queue=%d; no command sent\n", (unsigned)key, qid);
    return 0;
}

static int send_command(unsigned char b0, unsigned char b1, unsigned char b2) {
    int qid = command_queue(NULL);
    if (qid < 0)
        return 1;
    struct zigma_msg msg;
    uint32_t frame_len = 6;

    memset(&msg, 0, sizeof(msg));

    msg.mtype = 1;

    /* little-endian uint32 frame length */
    msg.data[0] = frame_len & 0xff;
    msg.data[1] = (frame_len >> 8) & 0xff;
    msg.data[2] = (frame_len >> 16) & 0xff;
    msg.data[3] = (frame_len >> 24) & 0xff;

    msg.data[4] = 0xaa;
    msg.data[5] = 0x03;

    msg.data[6] = b0;
    msg.data[7] = b1;
    msg.data[8] = b2;

    msg.data[9] = (unsigned char)(b0 + b1 + b2);

    printf("queue=%d command: "
           "%02x %02x %02x %02x %02x %02x\n",
           qid, msg.data[4], msg.data[5], msg.data[6], msg.data[7], msg.data[8], msg.data[9]);

    if (msgsnd(qid, &msg, sizeof(msg.data), IPC_NOWAIT) < 0) {
        perror("msgsnd");
        return 1;
    }

    return 0;
}

#include "zigma_experimental.h"

static bool ctl_auto_wake_enabled(void) {
    return experimental_read().auto_wakeup;
}

static int ctl_wake_if_asleep(int lock);
#include "zigma_navigation.h"
#include "zigma_manual.h"

static int reboot_robot(void) {
    int status;

    /*
     * The AM380 is a separate controller.  A plain Linux reboot leaves it
     * running and the two processors can come back out of sync.  This is the
     * same sequence used by the original firmware during an upgrade: hold the
     * AM380 in reset first, and reboot Linux only if that operation succeeds.
     */
    printf("Holding AM380 in reset and rebooting Linux...\n");
    fflush(NULL);

    status = system("/root/bin/hold380 && reboot");
    if (status < 0) {
        perror("system");
        return 1;
    }

    if (WIFEXITED(status)) {
        int exit_status = WEXITSTATUS(status);

        if (exit_status == 0) {
            printf("Reboot requested successfully\n");
            return 0;
        }

        fprintf(stderr, "Reboot command failed with exit status %d\n", exit_status);
    } else if (WIFSIGNALED(status)) {
        fprintf(stderr, "Reboot command terminated by signal %d\n", WTERMSIG(status));
    } else {
        fprintf(stderr, "Reboot command did not complete normally\n");
    }

    return 1;
}

#include "zigmactl_status.h"
#include "zigmactl_wake.h"

static int (*ctl_auto_wake_execute)(bool, int) = ctl_wake_locked;

static int ctl_wake_if_asleep(int lock) {
    if (!ctl_auto_wake_enabled())
        return 0;
    cJSON *s = nav_status();
    bool asleep = !strcmp(ns(s, "working_status"), "Hibernating");
    cJSON_Delete(s);
    if (!asleep)
        return 0;
    /* Wake owns this duplicate; the caller retains the same lock across both phases.
     * Wake independently validates fresh telemetry before sending any command. */
    int duplicate = fcntl(lock, F_DUPFD_CLOEXEC, 0);
    if (duplicate < 0)
        return 1;
    puts("Robot hibernating; waking before requested command");
    return ctl_auto_wake_execute(false, duplicate);
}

#include "zigma_area_command.h"

/* Parse 1..5 x,y,width,height rectangles without accepting empty fields,
 * fractional values, trailing input, or overflow before adding extents. */
static int ctl_cleanzone(int argc, char **argv) {
    bool dry = false;
    int fan = 0, first = 2;
    while (first < argc && !strncmp(argv[first], "--", 2)) {
        if (!strcmp(argv[first], "--dry-run") && !dry) {
            dry = true;
            first++;
        } else if (!strcmp(argv[first], "--fan") && !fan && first + 1 < argc &&
                   strlen(argv[first + 1]) == 1 && argv[first + 1][0] >= '1' &&
                   argv[first + 1][0] <= '3') {
            fan = argv[first + 1][0] - '0';
            first += 2;
        } else {
            goto usage;
        }
    }
    int count = argc - first;
    if (count < 1 || count > ZIGMA_AREA_MAX)
        goto usage;
    long p[ZIGMA_AREA_MAX * 4];
    for (int r = 0; r < count; r++) {
        const char *cursor = argv[first + r];
        long *q = p + 4 * r;
        for (int i = 0; i < 4; i++) {
            const char *digits = cursor;
            if (*digits == '-' || *digits == '+')
                digits++;
            if (*digits < '0' || *digits > '9')
                goto usage;
            char *end;
            errno = 0;
            q[i] = strtol(cursor, &end, 10);
            if (errno || q[i] < -20000 || q[i] > 40000)
                goto usage;
            if (i < 2 && q[i] > 20000)
                goto usage;
            if (i >= 2 && q[i] <= 0)
                goto usage;
            if (*end != (i == 3 ? '\0' : ','))
                goto usage;
            cursor = end + (i < 3);
        }
        q[2] += q[0];
        q[3] += q[1];
        if (q[2] > 20000 || q[3] > 20000)
            goto usage;
    }
    if (dry) {
        int rc = area_commands(p, count, true);
        if (!rc && fan)
            fprintf(stderr, "Would dispatch fan level %d after area cleaning starts\n", fan);
        return rc;
    }
    int lock = wake_lock();
    if (lock < 0) {
        fprintf(stderr, "Another control operation is running\n");
        return 6;
    }
    int rc = area_commands(p, count, false);
    if (!rc && fan) {
        /* The native controller may ignore a fan level selected before a
         * cleaning-mode transition. Dispatch it after the area command. */
        struct timespec delay = {0, 500000000L};
        while (nanosleep(&delay, &delay) < 0) {
            if (errno == EINTR)
                continue;
            perror("fan delay");
            rc = 1;
            break;
        }
        static const unsigned char native[] = {2, 0, 1};
        if (!rc && send_command(0x02, 0x24, native[fan - 1]))
            rc = 1;
        if (rc)
            fprintf(stderr, "Area cleaning was dispatched, but fan command failed\n");
    }
    close(lock);
    if (!rc)
        puts(fan ? "Area cleaning and fan command dispatched; execution not yet confirmed"
                 : "Area cleaning dispatched; execution not yet confirmed");
    return rc;
usage:
    fprintf(stderr, "Usage: zigmactl cleanzone [--dry-run] [--fan {1|2|3}] "
                    "x,y,w,h [x,y,w,h ...] (1-%d areas)\n"
                    "Use integer native control-grid coordinates; w and h must be positive, "
                    "and both corners must be within -20000..20000.\n", ZIGMA_AREA_MAX);
    return 2;
}

static void ctl_help(FILE *out) {
    fputs("zigmactl — Local robot control\n"
          "\n"
          "Usage: zigmactl <command> [options]\n"
          "\n"
          "STATUS\n"
          "  status [--json]          Show robot status\n"
          "  check-control           Check the local control queue\n"
          "  --version               Show installed version\n"
          "\n"
          "VACUUMING & MOPPING\n"
          "  clean [1-3]             Start cleaning (fan default: 3)\n"
          "  resume [1-3]            Resume cleaning (fan default: 3)\n"
          "  mop [1-3]               Start mopping (water default: 2)\n"
          "  setfan <1-3>            Set fan power without starting cleaning\n"
          "  setwater <1-3>          Set water flow without starting cleaning\n"
          "  pause                   Pause the current activity\n"
          "  dock                    Return to the charging dock\n"
          "\n"
          "  Fan power:   1 Quiet  ·  2 Normal  ·  3 Strong\n"
          "  Water flow:  1 Low    ·  2 Medium  ·  3 High\n"
          "  The fitted accessory determines vacuuming or mopping.\n"
          "\n"
          "NAVIGATION\n"
          "  cleanzone [--dry-run] [--fan 1-3] x,y,w,h [x,y,w,h ...]\n"
          "                          Clean up to 5 rectangles; optional fan applies after dispatch\n"
          "  goto <x> <y>            Send the robot to a map position\n"
          "  gotoblock <x> <y> [timeout_s]\n"
          "                          Go to a position and wait for arrival\n"
          "  dockblock [timeout_s]   Return to the dock and wait for arrival\n"
          "\n"
          "  Waiting timeout: 300 seconds by default; range 10–3600.\n"
          "\n"
          "MANUAL CONTROL\n"
          "  drive <direction> [duration]\n"
          "                          Move forward, backward, left or right\n"
          "  drive stop              Stop manual movement\n"
          "  stop                    Stop manual movement\n"
          "  hold <direction>        Move while receiving renewal input\n"
          "  manual-check            Check manual control availability\n"
          "\n"
          "  Drive duration: 100–10000 ms or 0.1s–10s.\n"
          "  Omit duration to run until Ctrl+C or drive stop.\n"
          "  Run 'zigmactl help drive' for details.\n"
          "\n"
          "WAKE & SETTINGS\n"
          "  wake [--check]          Wake the robot, or check wake availability\n"
          "  getvolume               Show speaker volume\n"
          "  setvolume <0-100>        Set speaker volume\n"
          "  reboot                  Restart the robot\n"
          "\n"
          "EXAMPLES\n"
          "  zigmactl status\n"
          "  zigmactl clean 2\n"
          "  zigmactl mop 1\n"
          "  zigmactl setwater 3\n"
          "  zigmactl cleanzone --dry-run 0,0,100,100\n"
          "  zigmactl cleanzone --fan 2 0,0,100,100 120,20,40,50\n"
          "\n"
          "Commands normally confirm dispatch, not physical completion.\n"
          "Check robot status afterwards.\n",
          out);
}

static int ctl_dispatch(int argc, char **argv) {
    if (argc == 1 || (argc == 2 && (!strcmp(argv[1], "help") || !strcmp(argv[1], "--help") ||
                                    !strcmp(argv[1], "-h")))) {
        ctl_help(stdout);
        return 0;
    }
    if (argc >= 2 && !strcmp(argv[1], "help")) {
        if (argc == 3 && !strcmp(argv[2], "drive")) {
            fputs("Usage: zigmactl drive <forward|backward|left|right> [duration]\n"
                  "Duration: 100..10000 milliseconds or 0.1s..10s.\n"
                  "Omit duration to run until Ctrl+C or 'zigmactl drive stop'.\n"
                  "Examples: zigmactl drive forward 500\n"
                  "          zigmactl drive left 0.5s\n"
                  "For streamed control: zigmactl hold <direction> < renewal-pipe\n"
                  "Send '.' at least every 250 ms; '!' or EOF stops movement.\n",
                  stdout);
            return 0;
        }
        fprintf(stderr, "Unknown help topic. Use 'zigmactl help' or 'zigmactl help drive'.\n");
        return 2;
    }
    if (argc >= 2 && !strcmp(argv[1], "cleanzone"))
        return ctl_cleanzone(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "wake")) {
        if (argc == 2)
            return ctl_wake(false);
        if (argc == 3 && !strcmp(argv[2], "--check"))
            return ctl_wake(true);
        fprintf(stderr, "Usage: zigmactl wake [--check]\n");
        return 2;
    }
    if (zigma_version_only(argc, argv, "zigmactl"))
        return 0;
    if (argc == 2 && !strcmp(argv[1], "check-control"))
        return check_control();
    if (argc >= 2 && !strcmp(argv[1], "status")) {
        if (argc == 2)
            return ctl_status(false);
        if (argc == 3 && !strcmp(argv[2], "--json"))
            return ctl_status(true);
        fprintf(stderr, "Usage: zigmactl status [--json]\n");
        return 2;
    }
    if (argc >= 2 && (!strcmp(argv[1], "drive") || !strcmp(argv[1], "stop") ||
                      !strcmp(argv[1], "hold") || !strcmp(argv[1], "manual-check")))
        return manual_cli(argc, argv);
    int x, y, timeout = 300;
    if (argc == 2 && !strcmp(argv[1], "getvolume"))
        return nav_volume(false, 0);
    if (argc == 3 && !strcmp(argv[1], "setvolume")) {
        if (!nav_int(argv[2], 0, 100, &x))
            return 2;
        return nav_volume(true, x);
    }
    if (argc >= 2 && (!strcmp(argv[1], "goto") || !strcmp(argv[1], "gotoblock"))) {
        bool block = !strcmp(argv[1], "gotoblock");
        if ((argc != 4 && !(block && argc == 5)) || !nav_int(argv[2], -20000, 20000, &x) ||
            !nav_int(argv[3], -20000, 20000, &y) ||
            (argc == 5 && !nav_int(argv[4], 10, 3600, &timeout)))
            return 2;
        return nav_move(x, y, false, block, timeout);
    }
    if (argc >= 2 && !strcmp(argv[1], "dockblock")) {
        if (argc > 3 || (argc == 3 && !nav_int(argv[2], 10, 3600, &timeout)))
            return 2;
        return nav_move(0, 0, true, true, timeout);
    }
    if (argc >= 2 && !strcmp(argv[1], "setheadingblock")) {
        fprintf(stderr, "Absolute heading control is not verified; no movement sent\n");
        return 7;
    }
    bool level_command = argc >= 2 && (!strcmp(argv[1], "clean") || !strcmp(argv[1], "resume") ||
                                       !strcmp(argv[1], "setfan") || !strcmp(argv[1], "mop") ||
                                       !strcmp(argv[1], "setwater"));
    if (argc < 2 || argc > 3 || (argc == 3 && !level_command)) {
        ctl_help(stderr);
        return 1;
    }

    if (level_command) {
        const bool water = !strcmp(argv[1], "mop") || !strcmp(argv[1], "setwater");
        const bool level_only = !strcmp(argv[1], "setfan") || !strcmp(argv[1], "setwater");
        const char *what = water ? "Water flow" : "Fan power";
        if (level_only && argc != 3) {
            fprintf(stderr, "Usage: zigmactl %s {1|2|3}\n", argv[1]);
            return 1;
        }
        /* Native fan table: Quiet=2, Normal=0, Strong=1 (sub-opcode 0x24).
         * Native water table: Low=2, Default=0, High=1 (sub-opcode 0x25); Max=3
         * is refused by the MCU. Both map levels 1..3 to the same bytes. A water
         * command also makes the MCU re-detect the dustbin or the water tank, and
         * changes nothing while the dustbin is fitted. */
        static const unsigned char native[] = {2, 0, 1};
        const unsigned char sub = water ? 0x25 : 0x24;
        int level = water ? 2 : 3;
        if (argc == 3) {
            if (strlen(argv[2]) != 1 || argv[2][0] < '1' || argv[2][0] > '3') {
                fprintf(stderr, "%s must be 1, 2 or 3\n", what);
                return 1;
            }
            level = argv[2][0] - '0';
        }
        if (send_command(0x02, sub, native[level - 1]))
            return 1;
        if (level_only)
            return 0;
        if (send_command(0x02, 0x22, 0x02))
            return 1;
        /* Some controllers ignore a fan selection made before cleaning.
         * Repeat only the selected level after start; never repeat start. */
        struct timespec delay = {0, 500000000L};
        while (nanosleep(&delay, &delay) < 0) {
            if (errno == EINTR)
                continue;
            perror(water ? "water delay" : "fan delay");
            return 1;
        }
        return send_command(0x02, sub, native[level - 1]);
    }

    if (!strcmp(argv[1], "pause"))
        return send_command(0x02, 0x26, 0x00);

    if (!strcmp(argv[1], "dock")) {
        int lock = wake_lock();
        if (lock < 0) {
            fprintf(stderr, "Another control operation is running\n");
            return 6;
        }
        int rc = ctl_wake_if_asleep(lock);
        if (!rc)
            rc = send_command(0x02, 0x22, 0x03);
        close(lock);
        return rc;
    }

    if (!strcmp(argv[1], "reboot"))
        return reboot_robot();

    fprintf(stderr, "Unknown command: %s\nRun 'zigmactl help' for available commands.\n", argv[1]);
    return 1;
}

/* Share the navigation lock with wake. Emergency pause remains available. */
int main(int argc, char **argv) {
    int lock = -1;
    if (argc >= 2 &&
        (!strcmp(argv[1], "clean") || !strcmp(argv[1], "resume") || !strcmp(argv[1], "setfan") ||
         !strcmp(argv[1], "mop") || !strcmp(argv[1], "setwater") || !strcmp(argv[1], "reboot"))) {
        lock = wake_lock();
        if (lock < 0) {
            fprintf(stderr, "Another control operation is running\n");
            return 6;
        }
    }
    int rc = ctl_dispatch(argc, argv);
    if (lock >= 0)
        close(lock);
    return rc;
}

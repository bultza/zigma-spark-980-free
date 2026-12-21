#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "../src/zigma_queue_identity.h"
static char test_lock_path[] = "/tmp/zigma-cleanzone-test-XXXXXX";
#define ZIGMA_WAKE_LOCK test_lock_path
int fake_msgget(key_t k, int flags);
int fake_msgsnd(int q, const void *message, size_t n, int flags);
static bool fake_receiver_hash(int q, const char *path, char hash[65]);
#define zones_receiver_hash fake_receiver_hash
#define msgget fake_msgget
#define msgsnd fake_msgsnd
#define main control_main
#include "../src/zigmactl.c"
#undef main
#define main area_main
#include "../src/zigma_area.c"
#undef main
static int sends, area_sends, fan_sends, lookups, identities, queue_fail, send_fail, fan_send_fail,
           identity_fail;
static bool robojet, bad_nav;
static char payload[4096];
static unsigned char fan_frame[4096];

static bool fake_receiver_hash(int q, const char *path, char hash[65]) {
    identities++;
    if (identity_fail)
        return false;
    assert(q == 9);
    if (!strcmp(path, "/root/hoslam/demo_rplidar")) {
        assert(robojet);
        strcpy(hash, bad_nav ? "unknown"
                             : "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c");
    } else {
        assert(!strcmp(path, "/root/app_server/wifi_app_server_grit"));
        strcpy(hash, robojet ? "8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c"
                             : "4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a");
    }
    return true;
}

int fake_msgget(key_t k, int flags) {
    assert(flags == 0);
    assert(k == ftok("/", 1) || k == ftok("/", 14));
    lookups++;
    if (queue_fail) {
        errno = ENOENT;
        return -1;
    }
    return 9;
}

int fake_msgsnd(int q, const void *message, size_t n, int flags) {
    assert(q == 9 && n == 4096 && flags == IPC_NOWAIT && *(const long *)message == 1);
    const unsigned char *data = (const unsigned char *)message + sizeof(long);
    if (data[0] == '{') {
        memcpy(payload, data, n);
        area_sends++;
    } else {
        assert(data[0] == 6 && area_sends > fan_sends);
        memcpy(fan_frame, data, n);
        fan_sends++;
    }
    sends++;
    if (send_fail || (fan_send_fail && data[0] == 6)) {
        errno = EAGAIN;
        return -1;
    }
    return 0;
}

static int run(const char *arg) {
    char *argv[] = {"zigmactl", "cleanzone", (char *)arg, NULL};
    return control_main(3, argv);
}

int main(void) {
    int fd = mkstemp(test_lock_path);
    assert(fd >= 0);
    close(fd);
    assert(!run("-20,10,40,30") && sends == 1 && identities == 1);
    assert(!strcmp(
        payload, "{\"ProtocolVersion\":\"1.0\",\"WorkStatus\":\"PlanningRect\",\"planning_rect_x\":"
                 "[-20,-20,20,20],\"planning_rect_y\":[10,40,40,10],\"cmd_origin\":\"app\"}"));
    for (size_t i = strlen(payload) + 1; i < sizeof payload; i++)
        assert(payload[i] == 0);
    char saved[4096];
    memcpy(saved, payload, sizeof saved);
    char *legacy[] = {"zigma-area", "-20", "10", "20", "40", NULL};
    assert(!area_main(5, legacy) && sends == 2 && !memcmp(saved, payload, sizeof saved));
    char *multi[] = {"zigmactl", "cleanzone", "-20,10,40,30", "50,60,20,20", NULL};
    assert(!control_main(4, multi) && sends == 3 && area_sends == 3);
    assert(!strcmp(payload,
                   "{\"ProtocolVersion\":\"1.0\",\"WorkStatus\":\"PlanningRect\","
                   "\"planning_rect_x\":[-20,-20,20,20,50,50,70,70],"
                   "\"planning_rect_y\":[10,40,40,10,60,80,80,60],\"cmd_origin\":\"app\"}"));
    char *with_fan[] = {"zigmactl", "cleanzone", "--fan", "2", "0,0,4,4", "10,10,4,4", NULL};
    assert(!control_main(6, with_fan) && sends == 5 && area_sends == 4 && fan_sends == 1);
    assert(fan_frame[4] == 0xaa && fan_frame[5] == 0x03 && fan_frame[6] == 0x02 &&
           fan_frame[7] == 0x24 && fan_frame[8] == 0x00);
    fan_send_fail = 1;
    assert(control_main(6, with_fan) == 1 && area_sends == 5 && fan_sends == 2);
    fan_send_fail = 0;
    const char *invalid[] = {"",
                             "1,2,3",
                             "1,2,3,4,5",
                             "1,2,,4",
                             "1,2,3,",
                             "1,2,0,4",
                             "1,2,-3,4",
                             "1,2,3,0",
                             "1,2,3,-4",
                             "1.5,2,3,4",
                             "nan,2,3,4",
                             "1,2,3,4x",
                             " 1,2,3,4",
                             "1, 2,3,4",
                             "1,2,3,4 ",
                             "20000,0,1,1",
                             "0,20000,1,1",
                             "-20001,0,1,1",
                             "0,-20001,1,1",
                             "0,0,40001,1",
                             "999999999999999999999999,0,1,1",
                             "0,0,999999999999999999999999,1"};
    sends = lookups = identities = 0;
    for (size_t i = 0; i < sizeof invalid / sizeof *invalid; i++)
        assert(run(invalid[i]) == 2);
    char *missing[] = {"zigmactl", "cleanzone", NULL};
    assert(control_main(2, missing) == 2);
    char *bad_options[] = {"zigmactl", "cleanzone", "--fan", "4", "0,0,1,1", NULL};
    assert(control_main(5, bad_options) == 2);
    char *six[] = {"zigmactl", "cleanzone", "0,0,1,1", "1,1,1,1", "2,2,1,1",
                   "3,3,1,1", "4,4,1,1", "5,5,1,1", NULL};
    assert(control_main(8, six) == 2);
    char *bad_second[] = {"zigmactl", "cleanzone", "0,0,1,1", "1,1,0,1", NULL};
    assert(control_main(4, bad_second) == 2);
    assert(!sends && !lookups && !identities);
    assert(!run("-20000,-20000,40000,40000"));
    assert(sends == 1);
    sends = lookups = identities = 0;
    char *dry[] = {"zigmactl", "cleanzone", "--dry-run", "-20,10,40,30", NULL};
    assert(!control_main(4, dry) && !sends && !lookups && !identities);
    char *dry_multi[] = {"zigmactl", "cleanzone", "--fan", "1", "--dry-run",
                         "-20,10,40,30", "50,60,20,20", NULL};
    assert(!control_main(7, dry_multi) && !sends && !lookups && !identities);
    dry[3] = "0,0,0,1";
    assert(control_main(4, dry) == 2 && !sends && !lookups);
    identity_fail = 1;
    assert(run("0,0,1,1") == 1 && !sends);
    identity_fail = 0;
    queue_fail = 1;
    assert(run("0,0,1,1") == 1 && !sends);
    queue_fail = 0;
    send_fail = 1;
    assert(run("0,0,1,1") == 1 && sends == 1);
    send_fail = 0;
    sends = 0;
    robojet = true;
    bad_nav = true;
    assert(run("0,0,1,1") == 1 && !sends);
    bad_nav = false;
    assert(!run("0,0,1,1") && sends == 1);
    sends = lookups = 0;
    fd = wake_lock();
    assert(fd >= 0);
    assert(run("0,0,1,1") == 6 && !sends && !lookups);
    close(fd);
    unlink(test_lock_path);
    puts("cleanzone: wire format, bounds, dry run, identity, transport and locking PASS");
    return 0;
}

/* Exercise the real shared dispatcher with controlled process/queue boundaries. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include "cJSON.h"
static int hashes, stats, sends, fail_at;
static unsigned char sent[4096];

static int lib_error(const char *s) {
    (void)s;
    return 1;
}

static int print_json(cJSON *o) {
    assert(cJSON_IsTrue(cJSON_GetObjectItem(o, "accepted")));
    assert(!strcmp(cJSON_GetObjectItem(o, "result")->valuestring, "delivered"));
    cJSON_Delete(o);
    return 0;
}

static bool map_image_hash(const char *p, const char *h) {
    hashes++;
    assert(!strcmp(p, hashes == 1 ? "/proc/42/exe" : "/proc/73/exe"));
    assert(!strcmp(h, hashes == 1 ? "app" : "nav"));
    return fail_at != hashes;
}

static bool zigma_native_process(int pid, const char *path) {
    assert(!strcmp(path, "/root/hoslam/demo_rplidar"));
    return pid == 73 && fail_at != 3;
}

static bool zigma_same_file(const char *p, const char *q) {
    assert(!strcmp(p, "/proc/73/exe"));
    (void)q;
    return fail_at != 4;
}

static bool native_identity(const char *pid, uint32_t *id) {
    assert(!strcmp(pid, "42"));
    *id = fail_at == 5 ? 22 : 21;
    return fail_at != 6;
}

static bool native_idle(const char *pid) {
    (void)pid;
    return fail_at != 7;
}

static key_t mock_ftok(const char *p, int n) {
    assert(!strcmp(p, "/") && n == 14);
    return fail_at == 8 ? -1 : 14;
}

static int mock_msgget(key_t k, int flags) {
    assert(k == 14 && flags == 0);
    return fail_at == 9 ? -1 : 8;
}

static int mock_msgctl(int q, int cmd, struct msqid_ds *info) {
    assert(q == 8 && cmd == IPC_STAT);
    stats++;
    memset(info, 0, sizeof *info);
    info->msg_lrpid = fail_at == 10 && stats == 2 ? 74 : 73;
    return fail_at == 11 ? -1 : 0;
}

static int mock_msgsnd(int q, const void *message, size_t n, int flags) {
    assert(q == 8 && n == 4096 && flags == IPC_NOWAIT);
    assert(*(const long *)message == 27);
    sends++;
    memcpy(sent, (const unsigned char *)message + sizeof(long), n);
    return fail_at == 12 ? -1 : 0;
}

#define ftok mock_ftok
#define msgget mock_msgget
#define msgctl mock_msgctl
#define msgsnd mock_msgsnd
#include "../src/zigma_map_delete_navigation.h"

int main(void) {
    struct navigation_map_pair pair = {"test", "app", "nav", "delivered"};
    unsigned char payload[4096] = {8, 0, 0, 0, 7, 0, 0, 0};
    assert(navigation_delete_message(7, 21, payload));
    assert(!navigation_delete_message(0, 21, payload));
    assert(!navigation_delete_message(21, 21, payload));
    assert(!navigation_delete_message(UINT32_MAX, 21, payload));
    assert(navigation_delete_message(7, 21, payload));
    for (fail_at = 0; fail_at <= 12; fail_at++) {
        sends = hashes = stats = 0;
        int rc = navigation_map_send("42", &pair, 21, payload);
        assert(rc == (fail_at ? 1 : 0));
        assert(sends == (!fail_at || fail_at == 12 ? 1 : 0));
        if (sends)
            assert(!memcmp(sent, payload, sizeof sent));
    }
    puts("Shared map dispatcher: wire, identities, receiver changes and queue errors PASS");
}

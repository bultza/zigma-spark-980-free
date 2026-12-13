#define _POSIX_C_SOURCE 200809L
#define main diagnostic_main
#include "../src/zigmactl.c"
#undef main
#include <pthread.h>
#include <assert.h>
#include <sys/mman.h>
#define Q 0x4a9004u
#define FIRST 0x4a9130u
#define END (FIRST + 50u)

static void *sleeper(void *unused) {
    (void)unused;
    for (;;)
        pause();
    return NULL;
}

static void planner_test(void) {
    unsigned char q[20] = {0}, j[12] = {0};
    uint32_t slot, next;
    mq_put32(q, FIRST);
    mq_put32(q + 4, END);
    q[16] = 10;
    q[18] = 5;
    j[8] = 1;
    j[9] = 0x9d;
    for (int release = 0; release < 2; release++) {
        mq_release_request = release;
        for (int i = 0; i < 10; i++) {
            mq_put32(q + 8, FIRST + 5 * i);
            mq_put32(q + 12, FIRST + 5 * i);
            assert(!mq_plan(q, j, 7, 0, &slot, &next));
            assert(slot == FIRST + 5 * (unsigned)i);
            assert(next == (i == 9 ? FIRST : slot + 5));
            assert(mq_plan(q, j, 26, 0, &slot, &next));
            assert(mq_plan(q, j, 7, 1, &slot, &next));
        }
        j[8] = 0;
        assert(mq_plan(q, j, 7, 0, &slot, &next));
        j[8] = 1;
        j[0] = 1;
        assert((mq_plan(q, j, 7, 0, &slot, &next) == 0) == (release != 0));
        j[0] = 0;
        mq_put32(q + 12, FIRST);
        assert(mq_plan(q, j, 7, 0, &slot, &next));
    }
    puts("PASS: queue planner positions, wrap and refusal guards");
}

/* Issue04: offsets in a sparse file stand in for /proc/<pid>/mem addresses. */
static void reviewed_profile_test(size_t index) {
    const struct manual_profile *saved = manual_fw;
    manual_fw = &manual_profiles[index];
    assert(manual_fw->release_key == 0xa2 && manual_fw->release_inactive);
    assert(manual_fw->nav_slots == manual_fw->nav_queue + 0x12c);
    const uint32_t first = manual_fw->nav_slots, end = first + 50;

    unsigned char q[20] = {0}, j[12] = {0};
    uint32_t slot, next;
    mq_put32(q, first);
    mq_put32(q + 4, end);
    mq_put32(q + 8, first + 25);
    mq_put32(q + 12, first + 25);
    q[16] = 10;
    q[18] = 5;
    j[8] = 1;
    for (unsigned k = 0x9d; k <= 0xa2; k++) {
        j[9] = (unsigned char)k;
        mq_release_request = 0;
        assert(!mq_plan(q, j, 7, 0, &slot, &next) && slot == first + 25 && next == first + 30);
    }
    j[9] = 0x9c;
    assert(mq_plan(q, j, 7, 0, &slot, &next));
    j[9] = 0xa3;
    assert(mq_plan(q, j, 7, 0, &slot, &next));
    j[9] = 0xa1;
    assert(mq_plan(q, j, 26, 0, &slot, &next));
    /* Issue04 may sit in mode 7 before tangent_follow sets active. */
    j[8] = 0;
    assert(!mq_plan(q, j, 7, 0, &slot, &next));
    j[8] = 1;
    /* Zigma's queue address must not satisfy the issue04 bounds. */
    mq_put32(q, 0x4a9130);
    assert(mq_plan(q, j, 7, 0, &slot, &next));
    mq_put32(q, first);

    char path[] = "/tmp/zigma-issue04-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0);
    unlink(path);
    mq_put32(q + 8, end - 5);
    mq_put32(q + 12, end - 5);
    for (int release = 1; release >= 0; release--) {
        unsigned char state[4], got[5], ptr[4];
        mq_put32(state, 7);
        j[9] = release ? 0xa1 : manual_fw->release_key;
        assert(!mq_write_at(fd, manual_fw->nav_queue, q, 20));
        assert(!mq_write_at(fd, manual_fw->nav_joy, j, 12));
        assert(!mq_write_at(fd, manual_fw->nav_mode, state, 4));
        mq_release_request = release;
        assert(!mq_publish(fd, 0));
        assert(!mq_read_at(fd, end - 5, got, 5) &&
               !mq_read_at(fd, manual_fw->nav_queue + 8, ptr, 4));
        /* 0xa1 drives right in issue04 joy_event; release must be neutral 0xa2. */
        assert(!memcmp(got, release ? "\x14\xa2\0\0\0" : "\x1b\0\0\0\0", 5));
        assert(mq_le32(ptr) == first);
        assert(mq_publish(fd, 1) == 4); /* active app timer refuses */
    }
    close(fd);

    struct manual_sample s = {.app_state = 2, .neutral = true, .empty = true, .state = 1};
    assert(!manual_initial_reason(&s));
    s.app_state = 1;
    assert(!manual_initial_reason(&s));
    s.state = 26;
    assert(!manual_initial_reason(&s));
    s.state = 2; /* on dock */
    assert(manual_initial_reason(&s));
    s.state = 0;
    assert(manual_initial_reason(&s));
    manual_fw = saved;
    s.state = 0;
    s.app_state = 1;
    assert(manual_initial_reason(&s)); /* Zigma keeps Standby 2 only */
    mq_release_request = 0;
    puts("PASS: issue04 profile planner, release/pause bytes and idle/standby guards");
}

int main(int argc, char **argv) {
    planner_test();
    for (size_t i = 1; i < sizeof manual_profiles / sizeof *manual_profiles; i++)
        reviewed_profile_test(i);

    mq_release_request = argc == 2 && !strcmp(argv[1], "release");
    int ready[2], go[2];
    if (pipe(ready) || pipe(go))
        return 2;
    pid_t child = fork();
    if (child < 0)
        return 2;
    if (!child) {
        close(ready[0]);
        close(go[1]);
        unsigned char *m = mmap((void *)0x4a8000, 8192, PROT_READ | PROT_WRITE,
                                MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
        if (m == MAP_FAILED)
            _exit(2);
        unsigned char *q = (void *)Q;
        mq_put32(q, FIRST);
        mq_put32(q + 4, END);
        mq_put32(q + 8, END - 5);
        mq_put32(q + 12, END - 5);
        q[16] = 10;
        q[18] = 5;
        mq_put32((void *)0x4a8c48, 7);
        unsigned char *j = (void *)0x4a9668;
        j[8] = 1;
        j[9] = 0x9d;
        if (mq_release_request) {
            j[0] = 200;
            j[2] = 200;
            j[4] = 200;
            j[6] = 200;
        }
        pthread_t t;
        if (pthread_create(&t, 0, sleeper, 0))
            _exit(2);
        char c = 'R';
        if (write(ready[1], &c, 1) != 1 || read(go[0], &c, 1) != 1)
            _exit(2);
        if (mq_le32(q + 8) != FIRST ||
            memcmp((void *)(END - 5), mq_release_request ? "\x14\xa1\0\0\0" : "\x1b\0\0\0\0", 5))
            _exit(4);
        _exit(0);
    }
    close(ready[1]);
    close(go[0]);
    char c;
    if (read(ready[0], &c, 1) != 1)
        return 2;
    int rc = mq_freeze(child);
    size_t frozen = mq_nt;
    if (!rc) {
        char path[80];
        snprintf(path, sizeof(path), "/proc/%d/mem", child);
        mq_mem = open(path, O_RDWR);
        if (mq_mem < 0 || mq_publish(mq_mem, 0))
            rc = -1;
    }
    mq_release();
    mq_mem = -1;
    mq_nt = 0;
    if (rc) {
        fprintf(stderr, "ptrace fixture unavailable/failed: %s\n", strerror(errno));
        kill(child, SIGKILL);
        waitpid(child, 0, 0);
        return 3;
    }
    c = 'G';
    if (write(go[1], &c, 1) != 1)
        return 2;
    int status;
    waitpid(child, &status, 0);
    if (frozen != 2 || !WIFEXITED(status) || WEXITSTATUS(status))
        return 4;
    puts("PASS: two-thread fixture quiesced, one event published with wrap, resumed and observed "
         "by child");
    return 0;
}

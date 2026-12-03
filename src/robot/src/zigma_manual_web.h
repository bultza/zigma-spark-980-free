#include "zigma_manual_lease.h"
/* Authenticated hold adapter. A start never sends a direction: only a fresh,
 * sequential renewal does. The child owns the independent absolute lease. */
static pid_t mw_pid;
static int mw_pipe = -1, mw_output = -1, mw_exit = -1;
static unsigned mw_seq;
static bool mw_expired;
static double mw_deadline;
static char mw_session[33], mw_log[2048];
static size_t mw_used;

static double mw_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void manual_web_release(void) {
    if (mw_pipe >= 0) {
        close(mw_pipe);
        mw_pipe = -1;
    }
}

static void manual_web_tick(void) {
    if (mw_pipe >= 0 && mw_now() >= mw_deadline) {
        mw_expired = true;
        fprintf(stderr, "Manual heartbeat expired (sequence %u, %.0f ms overdue)\n", mw_seq,
                (mw_now() - mw_deadline) * 1000);
        manual_web_release();
    }

    if (mw_pid > 0) {
        int status;
        pid_t done = waitpid(mw_pid, &status, WNOHANG);
        if (done == mw_pid) {
            mw_exit = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
            mw_pid = 0;
            manual_web_release();
        }
    }
    if (mw_output >= 0) {
        char buf[512];
        ssize_t n;
        while ((n = read(mw_output, buf, sizeof buf)) > 0) {
            size_t keep = (size_t)n;
            if (keep > sizeof(mw_log) - 1 - mw_used)
                keep = sizeof(mw_log) - 1 - mw_used;
            memcpy(mw_log + mw_used, buf, keep);
            mw_used += keep;
            mw_log[mw_used] = 0;
        }
    }
    if (!mw_pid && mw_output >= 0) {
        close(mw_output);
        mw_output = -1;
    }
}

static void mw_reply(int fd) {
    cJSON *o = cJSON_CreateObject();
    setstr(o, "session", mw_session);
    setnum(o, "sequence", mw_seq);
    setstr(o, "state",
           mw_pid ? (mw_pipe >= 0 ? "awaiting_renewal" : "release_requested") : "ended");
    if (!mw_pid) {
        setnum(o, "exit_code", mw_exit);
        setstr(o, "detail", mw_log);
    }
    json_response(fd, 200, o);
}

/* Admission is independent of browser button state. Never admit cached
 * Standby without a recent native link and a recent observer cache read. */
static bool mw_admit(const char *expected) {
    char *raw = status_file ? read_file(status_file, 65536) : NULL;
    cJSON *s = raw ? strict_json(raw) : NULL;
    free(raw);
    double now = (double)time(NULL);
    cJSON *cache = get(s, "cache_read_at"), *link = get(s, "local_link_received_at");
    bool ok = !strcmp(mode, "commands") && control_bin && s &&
              !strcmp(str(s, "working_status", ""), expected) &&
              !strcmp(str(s, "error", ""), "NoError") && cJSON_IsNumber(cache) &&
              cJSON_IsNumber(link) && now - cache->valuedouble >= -1 &&
              now - cache->valuedouble <= 15 && now - link->valuedouble >= -1 &&
              now - link->valuedouble <= 15;
    cJSON_Delete(s);
    return ok;
}

static void manual_web_api(int fd, const char *action, cJSON *input) {
    manual_web_tick();
    if (!strcmp(action, "wake")) {
        if (!experimental_read().auto_wakeup) {
            error_response(fd, 409, "Experimental wakeup is disabled");
            return;
        }
        if (mw_pid || !mw_admit("Hibernating")) {
            error_response(
                fd, 409,
                "Wake requires a sleeping robot with recent status and no active manual session");
            return;
        }
        char *args[] = {(char *)control_bin, "wake", NULL};
        int code = run_process_timed(args, NULL, 0, 20);
        if (code) {
            error_response(fd, 502,
                           "Wake was not confirmed; refresh robot status before trying again");
            return;
        }
        cJSON *result = cJSON_CreateObject();
        setstr(result, "state", "wake_confirmed");
        json_response(fd, 200, result);
        return;
    }
    if (!strcmp(action, "start")) {
        if (!experimental_read().manual_control) {
            error_response(fd, 409, "Experimental manual control is disabled");
            return;
        }
        const char *d = str(input, "direction", "");
        if (strcmp(d, "forward") && strcmp(d, "backward") && strcmp(d, "left") &&
            strcmp(d, "right")) {
            error_response(fd, 400, "Invalid direction");
            return;
        }
        if (strcmp(mode, "commands") || !control_bin) {
            error_response(fd, 409, "Manual control requires a connected robot");
            return;
        }
        if (!mw_admit("Standby")) {
            error_response(fd, 409,
                           "Manual control requires awake Standby, no error and recent status");
            return;
        }
        if (mw_pid) {
            error_response(fd, 409, "A manual session is still active or stopping");
            return;
        }
        unsigned char random[16];
        int random_fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
        ssize_t got = random_fd < 0 ? -1 : read(random_fd, random, sizeof random);
        if (random_fd >= 0)
            close(random_fd);
        if (got != sizeof random) {
            error_response(fd, 503, "Session unavailable");
            return;
        }
        int in[2], out[2];
        if (pipe(in)) {
            error_response(fd, 503, "Manual pipe unavailable");
            return;
        }
        if (pipe(out)) {
            close(in[0]);
            close(in[1]);
            error_response(fd, 503, "Manual output unavailable");
            return;
        }
        for (int i = 0; i < 2; i++) {
            fcntl(in[i], F_SETFD, FD_CLOEXEC);
            fcntl(out[i], F_SETFD, FD_CLOEXEC);
        }
        if (fcntl(in[1], F_SETFL, O_NONBLOCK) || fcntl(out[0], F_SETFL, O_NONBLOCK)) {
            for (int i = 0; i < 2; i++) {
                close(in[i]);
                close(out[i]);
            }
            error_response(fd, 503, "Manual pipe setup failed");
            return;
        }
        pid_t child = fork();
        if (child == 0) {
            if (dup2(in[0], STDIN_FILENO) < 0 || dup2(out[1], STDOUT_FILENO) < 0 ||
                dup2(out[1], STDERR_FILENO) < 0)
                _exit(127);
            long limit = sysconf(_SC_OPEN_MAX);
            if (limit < 0)
                limit = 1024;
            for (int n = 3; n < limit; n++)
                close(n);
            execl(control_bin, control_bin, "hold", d, (char *)NULL);
            _exit(127);
        }
        close(in[0]);
        close(out[1]);
        if (child < 0) {
            close(in[1]);
            close(out[0]);
            error_response(fd, 503, "Manual worker unavailable");
            return;
        }
        mw_pid = child;
        mw_pipe = in[1];
        mw_output = out[0];
        mw_exit = -1;
        mw_seq = 0;
        mw_expired = false;
        mw_used = 0;
        mw_log[0] = 0;
        mw_deadline = mw_now() + MANUAL_WEB_LEASE_SECONDS;
        for (int i = 0; i < 16; i++)
            snprintf(mw_session + 2 * i, 3, "%02x", random[i]);
        mw_reply(fd);
        return;
    }
    if (!*mw_session || strcmp(str(input, "session", ""), mw_session)) {
        error_response(fd, 409, "Manual session is no longer current");
        return;
    }
    if (!strcmp(action, "stop")) {
        manual_web_release();
        mw_reply(fd);
        return;
    }
    if (!strcmp(action, "status")) {
        mw_reply(fd);
        return;
    }
    if (!strcmp(action, "renew")) {
        if (!experimental_read().manual_control) {
            manual_web_release();
            error_response(fd, 409, "Experimental manual control is disabled");
            return;
        }
        cJSON *seq = get(input, "sequence");
        if (mw_expired) {
            error_response(
                fd, 409,
                "Manual heartbeat expired (1.5 s without renewal); release and press again");
            return;
        }
        if (!mw_pid || mw_pipe < 0) {
            error_response(fd, 409, "Manual worker ended or was released; release and press again");
            return;
        }
        if (!cJSON_IsNumber(seq) || seq->valuedouble != (double)mw_seq + 1) {
            error_response(fd, 409, "Manual renewal sequence rejected; release and press again");
            return;
        }
        char packet[18];
        snprintf(packet, sizeof packet, "@%016llx",
                 (unsigned long long)((mw_now() + MANUAL_WEB_LEASE_SECONDS) * 1000));
        if (write(mw_pipe, packet, 17) != 17) {
            manual_web_release();
            error_response(fd, 503, "Manual worker stopped accepting renewals");
            return;
        }
        mw_seq++;
        mw_deadline = mw_now() + MANUAL_WEB_LEASE_SECONDS;
        mw_reply(fd);
        return;
    }
    error_response(fd, 404, "Unknown manual action");
}

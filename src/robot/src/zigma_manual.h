/* Timed/leased manual control. Native queue exit; no SPI RX-to-TX replay. */
#include <dirent.h>
#include "zigma_manual_lease.h"
#include <limits.h>
#include "zigma_app_profile.h"
#include "zigma_manual_profile.h"
#include "zigma_native_identity.h"
#include "zigma_process.h"

static int manual_app, manual_nav;
static unsigned long long manual_app_tick, manual_nav_tick;
static const struct zigma_app_profile *manual_app_fw = &zigma_app_profiles[0];

/* Returns the manual profile whose navigation hash matches the running image. */
static const struct manual_profile *manual_nav_hash(int pid) {
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/exe", pid);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return NULL;
    mbedtls_sha256_context ctx;
    mbedtls_sha256_init(&ctx);
    int rc = mbedtls_sha256_starts(&ctx, 0);
    unsigned char buf[16384], digest[32];
    ssize_t n = 0;
    while (!rc && (n = read(fd, buf, sizeof buf)) > 0)
        rc = mbedtls_sha256_update(&ctx, buf, (size_t)n);
    if (n < 0)
        rc = 1;
    if (!rc)
        rc = mbedtls_sha256_finish(&ctx, digest);
    close(fd);
    mbedtls_sha256_free(&ctx);
    if (rc)
        return NULL;
    char hash[65];
    for (int i = 0; i < 32; i++)
        snprintf(hash + 2 * i, 3, "%02x", digest[i]);
    for (size_t i = 0; i < sizeof manual_profiles / sizeof *manual_profiles; i++)
        if (!strcmp(hash, manual_profiles[i].nav_sha256))
            return &manual_profiles[i];
    return NULL;
}

static bool manual_native_profile(void) {
    if (geteuid() != 0)
        return false;
    DIR *d = opendir("/proc");
    if (!d)
        return false;
    int app = 0, nav = 0, na = 0, nnative = 0;
    struct dirent *e;
    while ((e = readdir(d))) {
        int pid;
        if (!nav_int(e->d_name, 1, INT_MAX, &pid))
            continue;
        if (zigma_native_process(pid, "/root/app_server/wifi_app_server_grit")) {
            app = pid;
            na++;
        }
        if (zigma_native_process(pid, "/root/hoslam/demo_rplidar")) {
            nav = pid;
            nnative++;
        }
    }
    closedir(d);
    if (na != 1 || nnative != 1)
        return false;
    unsigned long long at = zigma_start_ticks(app), nt = zigma_start_ticks(nav);
    const struct zigma_app_profile *profile = zigma_app_profile_process(app);
    const struct manual_profile *fw = profile ? manual_nav_hash(nav) : NULL;
    /* Both executables must belong to the same reviewed pair. */
    if (!at || !nt || !fw || strcmp(profile->name, fw->app_profile))
        return false;
    if (at != zigma_start_ticks(app) || nt != zigma_start_ticks(nav))
        return false;
    manual_fw = fw;
    manual_app_fw = profile;
    manual_app = app;
    manual_nav = nav;
    manual_app_tick = at;
    manual_nav_tick = nt;
    return true;
}

static bool manual_native_alive(void) {
    return manual_app_tick && manual_nav_tick && zigma_start_ticks(manual_app) == manual_app_tick &&
           zigma_start_ticks(manual_nav) == manual_nav_tick &&
           zigma_native_process(manual_app, "/root/app_server/wifi_app_server_grit") &&
           zigma_native_process(manual_nav, "/root/hoslam/demo_rplidar");
}

#include "zigma_manual_exit.h"
static bool (*manual_read_sample)(struct manual_sample *) = manual_sample_native;
static int (*manual_event)(bool, double) = manual_event_native;
static bool (*manual_profile_check)(void) = manual_native_profile;
static bool (*manual_alive_check)(void) = manual_native_alive;

static int manual_send(const char *work) {
    char json[160];
    snprintf(json, sizeof json,
             "{\"ProtocolVersion\":\"1.0\",\"WorkStatus\":\"%s\",\"cmd_origin\":\"app\"}", work);
    return nav_json(1, json);
}

/* Both messages use the same ordered JSON queue: stop the app timer, then
 * request native motion pause. Success means queued, not physically stopped. */
static int manual_stop_messages(void) {
    int a = manual_send("MoveStop"), b = manual_send("Pause");
    return a || b ? 1 : 0;
}

static int manual_gate(void) {
    int fd = open(nav_path("ZIGMA_MANUAL_GATE", "/tmp/zigma-manual.gate"),
                  O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd < 0)
        return -1;
    struct stat st;
    if (fstat(fd, &st) || !S_ISREG(st.st_mode)) {
        close(fd);
        return -1;
    }
    return fd;
}

static int manual_generation(int fd, uint64_t *v, bool bump) {
    *v = 0;
    ssize_t n = pread(fd, v, sizeof *v, 0);
    if (n != 0 && n != (ssize_t)sizeof *v)
        return -1;
    if (bump) {
        if (*v == UINT64_MAX)
            return -1;
        (*v)++;
        if (pwrite(fd, v, sizeof *v, 0) != (ssize_t)sizeof *v)
            return -1;
    }
    return 0;
}

static bool manual_ready(bool initial) {
    cJSON *s = nav_status();
    const char *w = ns(s, "working_status"), *error = ns(s, "error");
    const char *reason = NULL;
    if (!manual_alive_check())
        reason = "native process identity changed or unavailable";
    else if (!nav_link(s))
        reason = "observer/cache communication missing or older than 15 seconds";
    else if (strcmp(error, "NoError"))
        reason = "robot reports an error or error status is missing";
    else if (strcmp(w, "Standby") && strcmp(w, "Pause") && strcmp(w, "CleanDone") &&
             (initial || strcmp(w, "DirectionControl")))
        reason = "working status does not permit manual control";
    if (reason)
        fprintf(stderr,
                "Manual control rejected: %s (working_status=%s error=%s cache_age=%.0fs "
                "link_age=%.0fs)\n",
                reason, *w ? w : "missing", *error ? error : "missing",
                (double)time(NULL) - nn(s, "cache_read_at"),
                (double)time(NULL) - nn(s, "local_link_received_at"));
    cJSON_Delete(s);
    return reason == NULL;
}

static const char *manual_initial_reason(const struct manual_sample *s) {
    if (s->app_error)
        return "native app reports an error";
    /* 70 is CleanDone in the reviewed app profiles. Keep all native guards. */
    if (!manual_standby(s->app_state) && s->app_state != 70)
        return "native app must be Standby or CleanDone (70)";
    if (!manual_idle_mode(s->state))
        return "navigation must be idle or paused (26)";
    if (s->timer)
        return "native direction timer is still active";
    if (!s->neutral)
        return "wheel commands are not neutral";
    if (!s->empty)
        return "native event queue is not empty";
    return NULL;
}

static bool manual_initial_check(void) {
    struct manual_sample s;
    if (!manual_read_sample(&s)) {
        fprintf(stderr, "Manual control rejected: cannot read a consistent native state\n");
        return false;
    }
    const char *reason = manual_initial_reason(&s);
    if (reason)
        fprintf(stderr,
                "Manual control rejected: %s (app_state=%u app_error=%u nav_state=%u timer=%u "
                "neutral=%d queue_empty=%d)\n",
                reason, s.app_state, s.app_error, s.state, s.timer, s.neutral, s.empty);
    return reason == NULL;
}

static void manual_wait(void) {
    struct timespec ts = {0, 20000000};
    nanosleep(&ts, NULL);
}

/* Never report a queued event as a confirmed controller exit. Hashes were
 * validated once at entry; PID/start/executable identity is rechecked throughout.
 * Budget is for software cleanup, not a physical braking-time guarantee. */
static void manual_note_entry(const struct manual_sample *s, bool *started) {
    if (started && s->state == 7 && s->app_state == 21 && !s->app_error)
        *started = true;
}

static int manual_finish(bool *started) {
    double begun = nav_clock(), deadline = begun + 2.5, quiet = -1;
    int transport = manual_stop_messages();
    struct manual_sample s = {0};
    const char *why = "sample unavailable";
    int event_rc = 0;
    bool saw_manual = started && *started;
    while (nav_clock() < deadline) {
        if (!manual_alive_check() || !manual_read_sample(&s))
            goto unconfirmed;
        manual_note_entry(&s, started);
        if (s.app_state == 21)
            saw_manual = true;
        if (!s.timer) {
            if (quiet < 0)
                quiet = nav_clock();
            if (nav_clock() - quiet >= 0.25)
                break;
        } else
            quiet = -1;
        if (nav_clock() - begun >= 0.6) {
            why = "app direction timer did not stop";
            goto unconfirmed;
        }
        manual_wait();
    }
    why = "app direction timer active at deadline";
    if (s.timer || nav_clock() >= deadline)
        goto unconfirmed;
    if (s.state != 7) {
        if (manual_idle_mode(s.state) && s.neutral && s.empty && manual_standby(s.app_state) &&
            !s.app_error)
            return transport ? 1 : 0;
        why = "navigation left manual mode but is not idle/standby";
        goto unconfirmed;
    }
    why = "manual mode without active joystick or with queued events";
    if ((!s.active && !manual_fw->release_inactive) || !s.empty)
        goto unconfirmed;
    why = "release event not published";
    if ((event_rc = manual_event(true, deadline)))
        goto unconfirmed;
    why = "release not observed";
    for (;;) {
        if (nav_clock() >= deadline || !manual_alive_check() || !manual_read_sample(&s))
            goto unconfirmed;
        manual_note_entry(&s, started);
        if (s.app_state == 21)
            saw_manual = true;
        if (s.timer || s.state != 7) {
            why = "state changed while waiting for release";
            goto unconfirmed;
        }
        if (s.neutral && s.empty && s.last == manual_fw->release_key)
            break;
        manual_wait();
    }
    why = "pause event not published";
    if ((event_rc = manual_event(false, deadline)))
        goto unconfirmed;
    why = "pause not observed";
    for (;;) {
        if (nav_clock() >= deadline || !manual_alive_check() || !manual_read_sample(&s))
            goto unconfirmed;
        if (s.timer) {
            why = "app direction timer restarted after pause";
            goto unconfirmed;
        }
        if (s.state == 26 && s.neutral && s.empty && manual_standby(s.app_state) && !s.app_error &&
            saw_manual) {
            fprintf(
                stderr,
                "Manual exit confirmed by controller in %.0f ms; physical braking not measured\n",
                (nav_clock() - begun) * 1000);
            return transport ? 1 : 0;
        }
        manual_wait();
    }
unconfirmed:
    fprintf(stderr,
            "Manual exit UNCONFIRMED after %.0f ms (%s, event=%d; profile=%s app_state=%u "
            "app_error=%u nav_state=%u timer=%u active=%u last=0x%02x neutral=%d "
            "queue_empty=%d); inspect robot, no automatic retry or reboot\n",
            (nav_clock() - begun) * 1000, why, event_rc, manual_fw->app_profile, s.app_state,
            s.app_error, s.state, s.timer, s.active, s.last, s.neutral, s.empty);
    return 8;
}

static bool manual_gate_lock(int fd) {
    double until = nav_clock() + 3.0;
    do {
        if (!flock(fd, LOCK_EX | LOCK_NB))
            return true;
        if (errno != EWOULDBLOCK && errno != EAGAIN && errno != EINTR)
            return false;
        manual_wait();
    } while (nav_clock() < until);
    return false;
}

/* Local pipe contract for the future web adapter: '.' renews a 750ms lease,
 * '!' releases, EOF releases, invalid input fails closed. Browser keepalives
 * must be forwarded only for an authenticated, currently pressed button. */
static int manual_lease_native(double *expires) {
    struct pollfd p = {.fd = STDIN_FILENO, .events = POLLIN};
    int r = poll(&p, 1, 0);
    if (r < 0)
        return errno == EINTR ? 0 : -1;
    if (!r)
        return 0;
    if (p.revents & (POLLERR | POLLNVAL))
        return -1;
    if (p.revents & (POLLIN | POLLHUP)) {
        /* A closed writer cancels even if older renewals remain buffered. */
        if (p.revents & POLLHUP)
            return 2;
        char b[17];
        ssize_t n = read(STDIN_FILENO, b, sizeof b);
        if (n == 0)
            return 2;
        if (n < 0)
            return errno == EINTR || errno == EAGAIN ? 0 : -1;
        /* Web adapter writes one atomic 17-byte packet: @ + 16 hex digits,
         * absolute CLOCK_MONOTONIC expiry in milliseconds. Never refresh a
         * delayed packet relative to its eventual delivery time. */
        if (b[0] == '@') {
            if (n != 17)
                return -1;
            uint64_t expiry = 0;
            for (int i = 1; i < 17; i++) {
                unsigned digit;
                if (b[i] >= '0' && b[i] <= '9')
                    digit = b[i] - '0';
                else if (b[i] >= 'a' && b[i] <= 'f')
                    digit = b[i] - 'a' + 10;
                else
                    return -1;
                expiry = (expiry << 4) | digit;
            }
            double deadline = expiry / 1000.0, now = nav_clock();
            if (deadline <= now)
                return 2;
            if (deadline > now + MANUAL_WEB_LEASE_SECONDS)
                return -1;
            *expires = deadline;
            return 1;
        }
        if (n > 16)
            return -1;
        bool renewal = false;
        for (ssize_t i = 0; i < n; i++) {
            if (b[i] == '!')
                return 2;
            if (b[i] == '.')
                renewal = true;
            else if (b[i] != '\n' && b[i] != '\r')
                return -1;
        }
        if (renewal) {
            *expires = nav_clock() + 0.75;
            return 1;
        }
    }
    return 0;
}

static int (*manual_lease)(double *) = manual_lease_native;

static int manual_stop(void) {
    if (!manual_profile_check()) {
        fprintf(stderr, "Unsupported or unavailable manual-control firmware\n");
        return 7;
    }
    int fd = manual_gate();
    if (fd < 0)
        return 1;
    uint64_t generation;
    int rc = 1;
    if (manual_gate_lock(fd)) {
        /* Serialize cancellation with every direction renewal, so no old
         * driver can enqueue another direction after this stop. */
        int invalidated = manual_generation(fd, &generation, true);
        rc = manual_finish(NULL);
        if (invalidated && rc == 0)
            rc = 1;
        flock(fd, LOCK_UN);
    }
    close(fd);
    if (!rc)
        puts("Controller reports manual mode exited; physical stop not measured");
    return rc;
}

static const char *manual_direction(const char *s) {
    if (!strcmp(s, "forward"))
        return "MoveFront";
    if (!strcmp(s, "backward"))
        return "MoveBack";
    if (!strcmp(s, "left"))
        return "MoveLeft";
    if (!strcmp(s, "right"))
        return "MoveRight";
    return NULL;
}

static const char *manual_opposite(const char *work) {
    if (!strcmp(work, "MoveFront"))
        return "MoveBack";
    if (!strcmp(work, "MoveBack"))
        return "MoveFront";
    if (!strcmp(work, "MoveLeft"))
        return "MoveRight";
    if (!strcmp(work, "MoveRight"))
        return "MoveLeft";
    return NULL;
}

/* Stored beside the generation counter under the same gate lock. /tmp keeps
 * this across CLI invocations, but not reboots. Zero means no prior request. */
static unsigned char manual_direction_id(const char *work) {
    const char *names[] = {"MoveFront", "MoveBack", "MoveLeft", "MoveRight"};
    for (unsigned char i = 0; i < 4; i++)
        if (!strcmp(work, names[i]))
            return i + 1;
    return 0;
}

static int manual_last_direction(int fd, unsigned char *last) {
    *last = 0;
    ssize_t n = pread(fd, last, 1, sizeof(uint64_t));
    return (n == 0 || (n == 1 && *last <= 4)) ? 0 : -1;
}

static int manual_run(const char *work, int milliseconds, bool held) {
    if (!manual_profile_check()) {
        fprintf(stderr, "Unsupported or unavailable manual-control firmware\n");
        return 7;
    }
    int lock = open(nav_path("ZIGMA_NAV_LOCK", "/tmp/zigma-navigation.lock"),
                    O_CREAT | O_RDWR | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (lock < 0 || flock(lock, LOCK_EX | LOCK_NB)) {
        if (lock >= 0)
            close(lock);
        fprintf(stderr, "Another navigation command is running\n");
        return 6;
    }
    if (!held) {
        int wake = ctl_wake_if_asleep(lock);
        if (wake) {
            close(lock);
            return wake;
        }
    }
    int fd = manual_gate(), rc = 1;
    uint64_t token = 0;
    if (fd < 0) {
        close(lock);
        return 1;
    }
    if (!manual_gate_lock(fd))
        goto done;
    if (!manual_ready(true)) {
        rc = 3;
        flock(fd, LOCK_UN);
        goto done;
    }
    if (!manual_initial_check()) {
        rc = 3;
        flock(fd, LOCK_UN);
        goto done;
    }
    if (manual_generation(fd, &token, true)) {
        flock(fd, LOCK_UN);
        goto done;
    }
    /* Install handlers before any direction is queued. */
    nav_cancelled = 0;
    struct sigaction sa = {0}, oldint, oldterm, oldhup;
    sa.sa_handler = nav_signal;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, &oldint)) {
        flock(fd, LOCK_UN);
        goto done;
    }
    if (sigaction(SIGTERM, &sa, &oldterm)) {
        sigaction(SIGINT, &oldint, NULL);
        flock(fd, LOCK_UN);
        goto done;
    }
    if (sigaction(SIGHUP, &sa, &oldhup)) {
        sigaction(SIGINT, &oldint, NULL);
        sigaction(SIGTERM, &oldterm, NULL);
        flock(fd, LOCK_UN);
        goto done;
    }
    double until = (milliseconds < 0 && !held
                        ? INFINITY
                        : nav_clock() + (held ? MANUAL_WEB_LEASE_SECONDS : milliseconds / 1000.0)),
           next = 0, next_sample = 0;
    bool renewed = !held, sent = false, started = false, requested = false;
    flock(fd, LOCK_UN);
    rc = 0;
    while (nav_clock() < until && !nav_cancelled) {
        if (held) {
            int lease = manual_lease(&until);
            if (lease == 2)
                break;
            if (lease < 0) {
                rc = 2;
                break;
            }
            if (lease == 1)
                renewed = true;
        }

        if (!manual_gate_lock(fd)) {
            rc = 1;
            break;
        }
        uint64_t current;
        int bad = manual_generation(fd, &current, false);
        if (bad || current != token) {
            rc = bad ? 1 : 130;
            flock(fd, LOCK_UN);
            break;
        }
        if (!manual_ready(false)) {
            rc = 3;
            flock(fd, LOCK_UN);
            break;
        }
        if (renewed && !nav_cancelled && nav_clock() < until && nav_clock() >= next) {
            bool first = !sent;
            sent = true; /* Even a partial two-command start requires cleanup. */
            if (first) {
                /* Prime once. Only a repeated requested direction adds a gap. */
                unsigned char last;
                if (manual_last_direction(fd, &last)) {
                    rc = 1;
                    sent = false;
                    flock(fd, LOCK_UN);
                    break;
                }
                bool repeated = last == manual_direction_id(work);
                const char *prime = manual_opposite(work);
                if (!prime || manual_send(prime)) {
                    rc = 1;
                    flock(fd, LOCK_UN);
                    break;
                }
                if (repeated) {
                    next = nav_clock() + 1.0;
                    /* The timed request retains its full duration after the gap.
                     * A web lease is never extended by this delay. */
                    if (!held && isfinite(until))
                        until += 1.0;
                    flock(fd, LOCK_UN);
                    manual_wait();
                    continue;
                }
                if (nav_cancelled || nav_clock() >= until) {
                    rc = 130;
                    flock(fd, LOCK_UN);
                    break;
                }
                if (held) {
                    int lease = manual_lease(&until);
                    if (lease == 2 || lease < 0) {
                        rc = lease < 0 ? 2 : 130;
                        flock(fd, LOCK_UN);
                        break;
                    }
                }
            }
            if (manual_send(work)) {
                rc = 1;
                flock(fd, LOCK_UN);
                break;
            }
            if (!requested) {
                unsigned char direction = manual_direction_id(work);
                if (pwrite(fd, &direction, 1, sizeof(uint64_t)) != 1) {
                    rc = 1;
                    flock(fd, LOCK_UN);
                    break;
                }
                requested = true;
            }
            next = nav_clock() + 0.5;
        }
        if (sent && nav_clock() >= next_sample) {
            struct manual_sample current_state;
            if (manual_read_sample(&current_state))
                manual_note_entry(&current_state, &started);
            next_sample = nav_clock() + 0.1;
        }
        flock(fd, LOCK_UN);
        manual_wait();
    }
    if (nav_cancelled || (sent && !requested && !rc))
        rc = 130;
    if (manual_gate_lock(fd)) {
        uint64_t current;
        int bad = manual_generation(fd, &current, false);
        /* Stop may finish after our deadline, bypassing the next loop check. */
        if (!bad && current != token && !rc)
            rc = 130;
        if (sent && (bad || current == token)) {
            int finish = manual_finish(&started);
            if (finish)
                rc = finish;
        }
        /* A separate stop already cancelled this generation; do not affect
         * any newer session by sending a second cleanup stop. */
        flock(fd, LOCK_UN);
    } else
        rc = 1;
    if (!rc && sent && !started) {
        fprintf(stderr, "Manual start UNCONFIRMED: direction queued but entry into manual mode was "
                        "not observed; idle exit verified; no automatic retry\n");
        rc = 9;
    }
    if (!rc) {
        if (sent)
            puts("Manual session ended; controller entry and exit verified; physical movement not "
                 "measured");
        else
            puts("Manual session ended without requesting movement");
    }
    sigaction(SIGINT, &oldint, NULL);
    sigaction(SIGTERM, &oldterm, NULL);
    sigaction(SIGHUP, &oldhup, NULL);
done:
    close(fd);
    close(lock);
    if (rc)
        fprintf(stderr, "Manual control ended (exit %d); inspect robot state\n", rc);
    return rc;
}

static int manual_drive(const char *work, int milliseconds) {
    return manual_run(work, milliseconds, false);
}

static int manual_check(void) {
    if (!manual_profile_check()) {
        fprintf(stderr, "Unsupported or unavailable manual-control firmware\n");
        return 7;
    }
    puts("Manual preflight (read only; no commands or events sent)");
    bool ready = manual_ready(true), native = manual_initial_check();
    if (!ready || !native)
        return 3;
    printf("Manual preflight passed: supported profile, fresh idle app, neutral wheels, timer off "
           "and empty queue (profile=%s app=%d nav=%d); state may change before drive\n",
           manual_fw->app_profile, manual_app, manual_nav);
    return 0;
}

static bool manual_duration(const char *text, int *ms) {
    size_t n = strlen(text);
    if (n > 1 && text[n - 1] == 's') {
        char b[24];
        if (n >= sizeof b)
            return false;
        memcpy(b, text, n - 1);
        b[n - 1] = 0;
        char *end;
        errno = 0;
        double seconds = strtod(b, &end);
        if (errno || !*b || *end || !isfinite(seconds) || seconds < 0.1 || seconds > 10)
            return false;
        *ms = (int)lround(seconds * 1000);
        return true;
    }
    return nav_int(text, 100, 10000, ms);
}

static int manual_cli(int argc, char **argv) {
    if (!strcmp(argv[1], "stop"))
        return argc == 2 ? manual_stop() : 2;
    if (!strcmp(argv[1], "manual-check"))
        return argc == 2 ? manual_check() : 2;
    if (!strcmp(argv[1], "hold")) {
        const char *w = argc == 3 ? manual_direction(argv[2]) : NULL;
        if (!w || isatty(STDIN_FILENO)) {
            fprintf(stderr, "Usage: zigmactl hold direction < renewal-pipe ('.' every <=250ms, '!' "
                            "or EOF to stop)\n");
            return 2;
        }
        return manual_run(w, 0, true);
    }
    if (argc == 3 && !strcmp(argv[2], "stop"))
        return manual_stop();
    const char *work = (argc == 3 || argc == 4) ? manual_direction(argv[2]) : NULL;
    int ms = -1;
    if (!work || (argc == 4 && !manual_duration(argv[3], &ms))) {
        fprintf(stderr, "Usage: zigmactl drive {forward|backward|left|right} [duration] (omit to "
                        "run until Ctrl+C or drive stop; 100..10000 milliseconds or 0.1s..10s), "
                        "stop, hold direction, manual-check\n");
        return 2;
    }
    return manual_drive(work, ms);
}

#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>
#include <poll.h>

static cJSON *call(const char *action, const char *body, int expected) {
    int pair[2];
    assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, pair));
    cJSON *in = cJSON_Parse(body);
    assert(in);
    manual_web_api(pair[0], action, in);
    cJSON_Delete(in);
    shutdown(pair[0], SHUT_WR);
    char out[8192];
    int n = read(pair[1], out, sizeof(out) - 1);
    assert(n > 0);
    out[n] = 0;
    char code[16];
    snprintf(code, sizeof code, " %d ", expected);
    assert(strstr(out, code));
    char *p = strstr(out, "\r\n\r\n");
    assert(p);
    cJSON *r = cJSON_Parse(p + 4);
    assert(r);
    close(pair[0]);
    close(pair[1]);
    return r;
}

static void nap(int ms) {
    struct timespec t = {ms / 1000, (ms % 1000) * 1000000};
    nanosleep(&t, NULL);
}

static void ended(void) {
    for (int i = 0; i < 100 && mw_pid; i++) {
        nap(20);
        manual_web_tick();
    }
    assert(!mw_pid);
}

static void telemetry(const char *work, const char *error, int age) {
    FILE *f = fopen(status_file, "w");
    assert(f);
    fprintf(f,
            "{\"working_status\":\"%s\",\"error\":\"%s\",\"cache_read_at\":%ld,\"local_link_"
            "received_at\":%ld}",
            work, error, (long)time(NULL) - age, (long)time(NULL) - age);
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc == 2 && !strcmp(argv[1], "wake"))
        return 0; /* Synthetic wake, no robot. */
    if (argc == 3 &&
        !strcmp(argv[1],
                "hold")) { /* Synthetic worker: no hardware, exit verifies that renewals arrived. */
        bool moved = false;
        for (;;) {
            struct pollfd p = {.fd = 0, .events = POLLIN};
            if (poll(&p, 1, 1500) <= 0)
                break;
            char packet[18] = {0};
            ssize_t n = read(0, packet, 17);
            if (n == 0)
                break;
            assert(n == 17 && packet[0] == '@');
            double expiry = strtoull(packet + 1, NULL, 16) / 1000.0;
            if (expiry <= mw_now())
                break;
            moved = true;
        }
        puts(moved ? "synthetic entry and exit" : "no entry");
        return moved ? 0 : 9;
    }
    signal(SIGPIPE, SIG_IGN);
    mode = "commands";
    control_bin = argv[0];
    char fixture[] = "/tmp/manual-web-status-XXXXXX";
    int fixture_fd = mkstemp(fixture);
    assert(fixture_fd >= 0);
    close(fixture_fd);
    status_file = fixture;
    telemetry("Standby", "NoError", 0);
    char experiments[512];
    snprintf(experiments, sizeof experiments, "%s.experiments", fixture);
    setenv("ZIGMA_EXPERIMENTAL_FILE", experiments, 1);
    assert(experimental_set("auto_wakeup", true));
    assert(experimental_set("manual_control", true));

    /* The HTTP route retains authentication before any worker can be created. */
    int auth[2];
    assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, auth));
    const char *request = "POST /api/manual/start HTTP/1.1\r\nHost: "
                          "127.0.0.1:8765\r\nContent-Type: application/json\r\nX-Zigma-Request: "
                          "1\r\nContent-Length: 23\r\n\r\n{\"direction\":\"forward\"}";
    assert(write(auth[1], request, strlen(request)) == (ssize_t)strlen(request));
    shutdown(auth[1], SHUT_WR);
    handle(auth[0]);
    char rejected[2048] = {0};
    assert(read(auth[1], rejected, sizeof rejected - 1) > 0);
    assert(strstr(rejected, " 401 ") && !mw_pid);
    close(auth[0]);
    close(auth[1]);

    cJSON *r = call("start", "{\"direction\":\"bad\"}", 400);
    cJSON_Delete(r);
    assert(!mw_pid);
    assert(experimental_set("manual_control", false));
    r = call("start", "{\"direction\":\"forward\"}", 409);
    cJSON_Delete(r);
    assert(!mw_pid);
    assert(experimental_set("auto_wakeup", false));
    telemetry("Hibernating", "NoError", 0);
    r = call("wake", "{}", 409);
    cJSON_Delete(r);
    assert(!mw_pid);
    assert(experimental_set("manual_control", true));
    assert(!experimental_read().auto_wakeup);
    r = call("wake", "{}", 409);
    cJSON_Delete(r);
    assert(experimental_set("auto_wakeup", true));
    telemetry("Standby", "NoError", 0);
    const char *blocked[] = {"Hibernating", "Pause",        "CleanDone",   "DirectionControl",
                             "AutoClean",   "BackCharging", "PileCharging"};
    for (unsigned i = 0; i < sizeof blocked / sizeof *blocked; i++) {
        telemetry(blocked[i], "NoError", 0);
        r = call("start", "{\"direction\":\"forward\"}", 409);
        cJSON_Delete(r);
        assert(!mw_pid);
    }
    telemetry("Standby", "NoError", 20);
    r = call("start", "{\"direction\":\"forward\"}", 409);
    cJSON_Delete(r);
    telemetry("Standby", "Error", 0);
    r = call("start", "{\"direction\":\"forward\"}", 409);
    cJSON_Delete(r);
    telemetry("Standby", "NoError", 0);
    r = call("wake", "{}", 409);
    cJSON_Delete(r);
    telemetry("Hibernating", "NoError", 0);
    r = call("wake", "{}", 200);
    assert(!strcmp(str(r, "state", ""), "wake_confirmed"));
    cJSON_Delete(r);
    telemetry("Standby", "NoError", 0);
    r = call("start", "{\"direction\":\"forward\"}", 200);
    char session[33];
    snprintf(session, sizeof session, "%s", str(r, "session", ""));
    cJSON_Delete(r);
    assert(strlen(session) == 32);
    r = call("start", "{\"direction\":\"left\"}", 409);
    cJSON_Delete(r);
    r = call("stop", "{\"session\":\"old\"}", 409);
    cJSON_Delete(r);
    assert(mw_pipe >= 0);
    char body[128];
    snprintf(body, sizeof body, "{\"session\":\"%s\",\"sequence\":1}", session);
    /* Holding beyond the finite drive maximum stays alive with fresh renewals. */
    for (unsigned seq = 1; seq <= 61; seq++) {
        snprintf(body, sizeof body, "{\"session\":\"%s\",\"sequence\":%u}", session, seq);
        r = call("renew", body, 200);
        cJSON_Delete(r);
        nap(180);
    }
    r = call("renew", body, 409);
    cJSON_Delete(r); /* replay rejected */
    /* A browser preconnection with no request bytes must not consume the lease. */
    int idle[2];
    assert(!socketpair(AF_UNIX, SOCK_STREAM, 0, idle));
    client_timeouts(idle[0]);
    double waiting = mw_now();
    handle(idle[0]);
    assert(mw_now() - waiting < 0.4);
    close(idle[0]);
    close(idle[1]);

    for (unsigned seq = 62; seq <= 63; seq++) {
        nap(650);
        snprintf(body, sizeof body, "{\"session\":\"%s\",\"sequence\":%u}", session, seq);
        r = call("renew", body, 200);
        cJSON_Delete(r);
    }
    r = call("stop", body, 200);
    assert(!strcmp(str(r, "state", ""), "release_requested"));
    cJSON_Delete(r);
    ended();
    assert(mw_exit == 0);
    r = call("renew", body, 409);
    cJSON_Delete(r);
    r = call("status", body, 200);
    assert(num(r, "exit_code", -1) == 0);
    cJSON_Delete(r);
    r = call("start", "{\"direction\":\"right\"}", 200);
    snprintf(body, sizeof body, "{\"session\":\"%s\",\"sequence\":1}", str(r, "session", ""));
    cJSON_Delete(r);
    nap(1700);
    r = call("renew", body, 409);
    cJSON_Delete(r);
    ended();
    assert(mw_exit == 9); /* late start never moves */
    r = call("start", "{\"direction\":\"backward\"}", 200);
    snprintf(body, sizeof body, "{\"session\":\"%s\",\"sequence\":1}", str(r, "session", ""));
    cJSON_Delete(r);
    r = call("renew", body, 200);
    cJSON_Delete(r);
    /* Stalled agent: child exits on its own, even before tick closes the pipe. */
    nap(1800);
    manual_web_tick();
    ended();
    assert(mw_exit == 0);
    unlink(fixture);
    unlink(experiments);
    strcat(experiments, ".lock");
    unlink(experiments);
    puts("manual web adapter PASS: lifetime >10s, expiry, replay, ownership, release and exit "
         "codes");
    return 0;
}

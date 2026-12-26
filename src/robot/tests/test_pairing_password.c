/* Local-only portal regression: temporary credentials and loopback HTTP. */
#define main network_main
#include "../src/zigma_network.c"
#undef main
#include <assert.h>

static void request(const char *route, const char *body, const char *expected) {
    struct sockaddr_in address;
    socklen_t size = sizeof address;
    assert(getsockname(portal, (struct sockaddr *)&address, &size) == 0);
    int client = socket(AF_INET, SOCK_STREAM, 0);
    assert(client >= 0);
    assert(connect(client, (struct sockaddr *)&address, size) == 0);
    char text[4096];
    int n = snprintf(text, sizeof text,
        "POST %s HTTP/1.1\r\nHost: 192.168.99.1\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: %zu\r\n\r\n%s",
        route, strlen(body), body);
    assert(send(client, text, n, 0) == n);
    assert(portal_step() == 0);
    n = recv(client, text, sizeof text - 1, 0);
    assert(n > 0);
    text[n] = 0;
    /* Read the body too when TCP delivers headers separately. */
    while (!strstr(text, expected) && n < (int)sizeof text - 1) {
        ssize_t got = recv(client, text + n, sizeof text - 1 - n, 0);
        if (got <= 0) break;
        n += got;
        text[n] = 0;
    }
    assert(strstr(text, expected));
    close(client);
}

int main(void) {
    char directory[] = "/tmp/zigma-pair-password-XXXXXX";
    assert(mkdtemp(directory));
    runtime = directory;
    char file[1024], actual[129];
    assert(join(file, sizeof file, directory, "access.token"));
    web_access_key = file;
    assert(private_write(file, "previous-password"));
    strcpy(csrf, "session-token");
    portal = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in address = {.sin_family = AF_INET, .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    assert(bind(portal, (struct sockaddr *)&address, sizeof address) == 0);
    assert(listen(portal, 4) == 0);
    request("/web-password", "token=wrong&web_password=buyer-password&web_repeat=buyer-password", "expired setup session");
    assert(access_key_read(file, actual) && !strcmp(actual, "previous-password"));
    request("/web-password", "token=session-token&web_password=buyer-password&web_repeat=different-password", "Could not save");
    request("/web-password", "token=session-token&web_password=short&web_repeat=short", "Could not save");
    request("/web-password", "token=session-token&web_password=buyer+password&web_repeat=buyer+password", "Could not save");
    request("/web-password", "token=session-token&web_password=buyer-password&web_password=other-password&web_repeat=buyer-password", "incomplete or invalid");
    assert(access_key_read(file, actual) && !strcmp(actual, "previous-password"));
    request("/web-password", "token=session-token&web_password=buyer-password&web_repeat=buyer-password", "Web password changed");
    assert(access_key_read(file, actual) && !strcmp(actual, "buyer-password"));
    struct stat st;
    assert(stat(file, &st) == 0 && (st.st_mode & 0777) == 0600);
    assert(!access_key_valid("short"));
    char boundary[130];
    memset(boundary, 'x', 129); boundary[129] = 0;
    assert(!access_key_valid(boundary));
    boundary[128] = 0;
    assert(access_key_valid(boundary));
    close(portal);
    unlink(file);
    assert(symlink("missing", file) == 0);
    assert(!pairing_web_password("buyer-password", "buyer-password"));
    unlink(file);
    char error[1024];
    assert(join(error, sizeof error, directory, "pairing-last-error"));
    unlink(error);
    rmdir(directory);
    puts("Pairing password tests passed");
    return 0;
}

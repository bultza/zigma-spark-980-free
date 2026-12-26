/* Verify a running agent rejects the old bearer after physical pairing. */
#define main agent_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>
int main(void) {
    char directory[] = "/tmp/zigma-pair-auth-XXXXXX";
    assert(mkdtemp(directory));
    snprintf(data_dir, sizeof data_dir, "%s", directory);
    mode = "local";
    char file[1024];
    path(file, sizeof file, "access.token");
    assert(atomic_write(file, "previous-password"));
    assert(authorized("GET /api/status HTTP/1.1\r\nAuthorization: Bearer previous-password\r\n\r\n"));
    assert(atomic_write(file, "buyer-password"));
    assert(!authorized("GET /api/status HTTP/1.1\r\nAuthorization: Bearer previous-password\r\n\r\n"));
    assert(authorized("GET /api/status HTTP/1.1\r\nAuthorization: Bearer buyer-password\r\n\r\n"));
    assert(atomic_write(file, "invalid"));
    assert(!authorized("GET /api/status HTTP/1.1\r\nAuthorization: Bearer buyer-password\r\n\r\n"));
    unlink(file);
    rmdir(directory);
    puts("Pairing password authentication tests passed");
    return 0;
}

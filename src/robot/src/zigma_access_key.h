/* Shared web credential validation and bounded reload. */
#ifndef ZIGMA_ACCESS_KEY_H
#define ZIGMA_ACCESS_KEY_H
static bool access_key_valid(const char *key) {
    size_t n = strlen(key);
    if (n < 12 || n > 128)
        return false;
    for (const unsigned char *p = (const unsigned char *)key; *p; p++)
        if (*p < 33 || *p > 126)
            return false;
    return true;
}

static bool access_key_read(const char *file, char out[129]) {
    int fd = open(file, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0)
        return false;
    struct stat st;
    char text[130] = {0};
    bool ok = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size >= 12 && st.st_size <= 129;
    size_t used = 0;
    while (ok && used < (size_t)st.st_size) {
        ssize_t n = read(fd, text + used, (size_t)st.st_size - used);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            ok = false;
            break;
        }
        used += (size_t)n;
    }
    close(fd);
    if (used && text[used - 1] == '\n')
        text[--used] = 0;
    ok = ok && strlen(text) == used && access_key_valid(text);
    if (ok)
        memcpy(out, text, used + 1);
    memset(text, 0, sizeof text);
    return ok;
}
#endif

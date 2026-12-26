/* Synthetic fixtures only; no vendor maps or robot access. */
#define main maps_program_main
#include "../src/zigma_maps.c"
#undef main
#include <assert.h>

static void fixture(unsigned char *b, unsigned version) {
    memset(b, 0, 325);
    memcpy(b, "relo", 4);
    put32(b + 4, version);
    put32(b + 8, 325);
    put32(b + 20, 1);
    unsigned char *g = b + 196;
    memcpy(g, "GRID", 4);
    put32(g + 4, 2);
    put32(g + 8, 129);
    double resolution = 0.05;
    memcpy(g + 16, &resolution, 8);
    put32(g + 40, 2);
    put32(g + 44, 2);
    put32(g + 76, 4);
    put32(g + 80, 9);
    /* One LZ4 literal block: unknown, free, midpoint, occupied. */
    memcpy(g + 120, (unsigned char[]){0x80, 0, 0, 1, 0, 0, 64, 255, 127}, 9);
}

static void write_fixture(int dir, const unsigned char *b, size_t size) {
    int fd = openat(dir, "MAP_1", O_WRONLY | O_CREAT | O_TRUNC, 0600);
    assert(fd >= 0);
    assert(write(fd, b, size) == (ssize_t)size);
    close(fd);
}

static void checksum2(unsigned char *b, size_t size) {
    put32(b + 8, size);
    put32(b + 152, 0);
    uint32_t sum = 0;
    for (size_t i = 0; i < size; i++)
        sum += b[i];
    put32(b + 152, sum);
}

static size_t fixture2(unsigned char *b, bool unpacked) {
    memset(b, 0, 325);
    memcpy(b, "relo", 4);
    put32(b + 4, 2);
    put32(b + 20, 1);
    put32(b + 156, 12);
    put32(b + 172, 16);
    size_t p = 196; /* Grid2D starts after its length at 192. */
    b[p++] = 10;
    b[p++] = 35;
    b[p++] = 9;
    double res = .05;
    memcpy(b + p, &res, 8);
    p += 8;
    b[p++] = 18;
    b[p++] = 18;
    b[p++] = 9;
    double max = 2;
    memcpy(b + p, &max, 8);
    p += 8;
    b[p++] = 17;
    max = 3;
    memcpy(b + p, &max, 8);
    p += 8;
    b[p++] = 26;
    b[p++] = 4;
    b[p++] = 8;
    b[p++] = 2;
    b[p++] = 16;
    b[p++] = 2;
    unsigned char cells[] = {0, 1, 128, 128, 1, 255, 255, 1, 0, 255, 1, 2, 3};
    if (!unpacked) {
        b[p++] = 18;
        b[p++] = sizeof cells;
        memcpy(b + p, cells, sizeof cells);
        p += sizeof cells;
    } else {
        for (size_t i = 0; i < sizeof cells;) {
            b[p++] = 16;
            do {
                b[p++] = cells[i];
            } while (cells[i++] & 128);
        }
    }
    b[p++] = 34;
    b[p++] = 0; /* ProbabilityGrid */
    put32(b + 192, p - 196);
    put32(b + p, 0);
    p += 4;
    checksum2(b, p);
    return p;
}

static void test_v2(int dir) {
    unsigned char b[325];
    struct map m;
    for (unsigned unpacked = 0; unpacked < 2; unpacked++) {
        size_t n = fixture2(b, unpacked);
        write_fixture(dir, b, n);
        assert(read_map(dir, 1, &m));
        assert(m.protobuf);
        assert(restore_checksum(&m));
        assert(restore_format_supported(&robojet_map_profile, &m, false));
        assert(!restore_format_supported(&map_profiles[0], &m, false));
        cJSON *p = preview(&m);
        assert(p);
        assert(!strcmp(string(p, "pixels"), "000180ff"));
        cJSON *origin = item(p, "grid_origin");
        assert(fabs(cJSON_GetArrayItem(origin, 0)->valuedouble - 60) < 1e-6);
        assert(fabs(cJSON_GetArrayItem(origin, 1)->valuedouble - 40) < 1e-6);
        cJSON_Delete(p);
        free(m.data);
        /* Every truncation must fail, even with repaired outer size/checksum. */
        for (size_t len = 160; len < n; len++) {
            unsigned char shortmap[325];
            memcpy(shortmap, b, len);
            checksum2(shortmap, len);
            write_fixture(dir, shortmap, len);
            assert(!read_map(dir, 1, &m));
        }
    }
    size_t n = fixture2(b, false);
    b[n - 1] ^= 1;
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* checksum */
    n = fixture2(b, false);
    put32(b + 192, UINT32_MAX);
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m));
    n = fixture2(b, false);
    b[230] = 3;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* dimensions/count */
    n = fixture2(b, false);
    b[235] = 128;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* merged varint: missing cell */
    n = fixture2(b, false);
    b[n - 6] = 42;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* TSDF */
    n = fixture2(b, false);
    b[240] = 128;
    b[241] = 128;
    b[242] = 2;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* occupancy 32768 */
    n = fixture2(b, false);
    b[244] = 128;
    b[245] = 2;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m)); /* auxiliary 256 */
    /* Exercise parser boundaries without any allocations or native calls. */
    unsigned char bad[] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 2};
    struct map_pb pb = {bad, bad + sizeof bad};
    uint64_t v;
    assert(!map_varint(&pb, &v));
}

static void legacy_sum(unsigned char *b, size_t n, unsigned version) {
    size_t check = version ? 152 : 20;
    put32(b + 8, n);
    put32(b + check, 0);
    uint32_t sum = 0;
    for (size_t i = 0; i < n - 4; i++)
        sum += b[i];
    put32(b + check, sum);
}

static void test_legacy(int dir) {
    unsigned char b[325];
    struct map m;
    for (unsigned version = 0; version < 2; version++) {
        size_t n = fixture2(b, false) - 4;
        put32(b + 4, version);
        if (!version) {
            memmove(b + 24, b + 156, n - 156);
            n -= 132;
        } else
            put32(b + 20, 12); /* This is not the filename slot. */
        legacy_sum(b, n, version);
        write_fixture(dir, b, n);
        legacy_preview_only = false;
        assert(!read_map(dir, 1, &m));
        legacy_preview_only = true;
        assert(read_map(dir, 1, &m));
        assert(!restore_format_supported(&robojet_map_profile, &m, false));
        cJSON *p = preview(&m);
        assert(p && !strcmp(string(p, "pixels"), "000180ff"));
        assert(!strcmp(string(p, "identity_source"), "filename_slot"));
        assert(restore_format_supported(&issue15_map_profile, &m, false) == (version == 1));
        if (version) {
            assert(!strcmp(string(p, "native_reference_id"), "12"));
            assert(restore_checksum(&m));
        } else
            assert(!item(p, "native_reference_id"));
        cJSON_Delete(p);
        char libpath[] = "/tmp/legacy-library-XXXXXX";
        assert(mkdtemp(libpath));
        int lib = open(libpath, O_RDONLY | O_DIRECTORY);
        assert(lib >= 0);
        char source[64];
        snprintf(source, sizeof source, "/proc/self/fd/%d", dir);
        cJSON *request = cJSON_CreateObject();
        cJSON_AddStringToObject(request, "uid", "0123456789abcdef0123456789abcdef");
        cJSON_AddStringToObject(request, "id", "1");
        cJSON_AddStringToObject(request, "name", "Legacy map");
        cJSON_AddStringToObject(request, "source_dir", source);
        cJSON_AddStringToObject(request, "revision", m.revision);
        /* save_copy rejects symlink source directories; use the real fixture path. */
        char actual[1024] = {0};
        assert(readlink(source, actual, sizeof actual - 1) > 0);
        cJSON_ReplaceItemInObjectCaseSensitive(request, "source_dir", cJSON_CreateString(actual));
        const char *error = NULL;
        cJSON *saved = save_copy(lib, request, &error);
        assert(saved && !error);
        struct map copied;
        assert(read_named_map(lib, "0123456789abcdef0123456789abcdef.map", 1, &copied));
        assert(copied.size == m.size && !memcmp(copied.data, m.data, m.size));
        assert(!restore_format_supported(&robojet_map_profile, &copied, false));
        free(copied.data);
        if (version) {
            int zero = openat(dir, "MAP_0", O_WRONLY | O_CREAT | O_EXCL, 0600);
            assert(zero >= 0 && write(zero, b, n) == (ssize_t)n);
            close(zero);
            cJSON_AddStringToObject(request, "operation_uid", "fedcba9876543210fedcba9876543210");
            cJSON *inventory_before = issue15_inventory(actual);
            assert(inventory_before && cJSON_GetArraySize(inventory_before) == 2);
            assert(restore_backup_all(lib, request, &error));
            cJSON *inventory_after = issue15_inventory(actual);
            assert(inventory_after && cJSON_Compare(inventory_before, inventory_after, true));
            cJSON_Delete(inventory_before);
            cJSON_Delete(inventory_after);
            for (unsigned slot = 0; slot < 2; slot++) {
                char uid[33], file[48];
                snprintf(uid, sizeof uid, "%.24s%08x", string(request, "operation_uid"), slot);
                cJSON *backup = manifest(lib, uid);
                assert(backup && !strcmp(string(backup, "native_reference_id"), "12"));
                cJSON_Delete(backup);
                lib_path(file, uid, "map");
                unlinkat(lib, file, 0);
                lib_path(file, uid, "json");
                unlinkat(lib, file, 0);
            }
            /* The library slot 0 must dispatch header reference 12, never slot 0. */
            cJSON *zero_request = cJSON_Duplicate(request, 1);
            putstr(zero_request, "id", "0");
            putstr(zero_request, "uid", "11111111111111111111111111111111");
            cJSON *zero_copy = save_copy(lib, zero_request, &error);
            assert(zero_copy && !error);
            putstr(zero_request, "library_dir", libpath);
            putstr(zero_request, "version", string(zero_copy, "version"));
            putstr(zero_request, "active_id", "0");
            putstr(zero_request, "confirmation_text", "RESTORE");
            putbool(zero_request, "confirm", true);
            char *dry = cJSON_PrintUnformatted(zero_request);
            FILE *output = tmpfile();
            assert(output);
            fflush(stdout);
            int out = dup(1);
            assert(out >= 0 && dup2(fileno(output), 1) >= 0);
            assert(!native_restore_command("2", dry, true));
            fflush(stdout);
            assert(dup2(out, 1) >= 0);
            close(out);
            rewind(output);
            char result[2048] = {0};
            assert(fread(result, 1, sizeof result - 1, output) > 0);
            fclose(output);
            cJSON *wire = cJSON_Parse(result);
            if (item(wire, "error"))
                fprintf(stderr, "Restore dry-run: %s\n", result);
            assert(wire && !strcmp(string(wire, "HisMapId"), "12") &&
                   cJSON_IsTrue(item(wire, "dry_run")));
            assert(!unlink(string(wire, "HisFilePath")));
            char stage[96];
            snprintf(stage, sizeof stage, "/tmp/zigma-restore-%s",
                     string(zero_request, "operation_uid"));
            assert(!rmdir(stage));
            cJSON_Delete(wire);
            free(dry);
            cJSON_Delete(zero_copy);
            cJSON_Delete(zero_request);
            unlinkat(lib, "11111111111111111111111111111111.map", 0);
            unlinkat(lib, "11111111111111111111111111111111.json", 0);
            unlinkat(dir, "MAP_0", 0);
            assert(symlinkat("MAP_1", dir, "MAP_0") == 0);
            assert(!restore_backup_all(lib, request, &error) && error);
            unlinkat(dir, "MAP_0", 0);
            /* Directory iteration can save MAP_1 before rejecting MAP_0. */
            for (unsigned slot = 0; slot < 2; slot++) {
                char uid[33], file[48];
                snprintf(uid, sizeof uid, "%.24s%08x", string(request, "operation_uid"), slot);
                lib_path(file, uid, "map");
                unlinkat(lib, file, 0);
                lib_path(file, uid, "json");
                unlinkat(lib, file, 0);
            }
        }
        cJSON_Delete(saved);
        cJSON_Delete(request);
        unlinkat(lib, "0123456789abcdef0123456789abcdef.map", 0);
        unlinkat(lib, "0123456789abcdef0123456789abcdef.json", 0);
        unlinkat(lib, ".lock", 0);
        close(lib);
        assert(!rmdir(libpath));
        free(m.data);
        /* Repaired checksums must not hide truncation or invalid framing. */
        for (size_t len = version ? 168 : 36; len < n; len++) {
            unsigned char cut[325];
            memcpy(cut, b, len);
            legacy_sum(cut, len, version);
            write_fixture(dir, cut, len);
            assert(!read_map(dir, 1, &m));
        }
        b[12] ^= 1;
        write_fixture(dir, b, n);
        assert(!read_map(dir, 1, &m));
        b[12] ^= 1;
        put32(b + (version ? 192 : 60), UINT32_MAX);
        legacy_sum(b, n, version);
        write_fixture(dir, b, n);
        assert(!read_map(dir, 1, &m));
    }
    legacy_preview_only = false;
}

static size_t fixture4(unsigned char *b) {
    unsigned char old[325];
    fixture(old, 6);
    memset(b, 0, 400);
    memcpy(b, old, 156);
    put32(b + 4, 4);
    put32(b + 156, 12);
    put32(b + 172, 16);
    put32(b + 192, 129);
    memcpy(b + 196, old + 196, 129);
    size_t p = 325;
    for (unsigned i = 0; i < 3; i++) {
        put32(b + p, 4);
        put32(b + p + 4, i);
        p += 8;
    }
    checksum2(b, p);
    return p;
}

static void test_v4(int dir) {
    unsigned char b[400];
    size_t n = fixture4(b);
    struct map m;
    write_fixture(dir, b, n);
    legacy_preview_only = false;
    assert(!read_map(dir, 1, &m));
    legacy_preview_only = true;
    assert(read_map(dir, 1, &m));
    assert(!m.protobuf && m.w == 2 && m.h == 2);
    cJSON *p = preview(&m);
    assert(p && !strcmp(string(p, "pixels"), "000180ff"));
    assert(cJSON_IsTrue(item(p, "read_only")));
    assert(!strcmp(string(p, "identity_source"), "filename_and_header"));
    for (size_t i = 0; i < sizeof(map_profiles) / sizeof(*map_profiles); i++)
        assert(!restore_format_supported(&map_profiles[i], &m, false));
    assert(!restore_format_supported(&robojet_map_profile, &m, false));
    assert(restore_checksum(&m));
    assert(restore_format_supported(&xstyle_map_profile, &m, false));
    cJSON_Delete(p);
    free(m.data);
    for (size_t len = 180; len < n; len++) {
        fixture4(b);
        checksum2(b, len);
        write_fixture(dir, b, len);
        assert(!read_map(dir, 1, &m));
    }
    const size_t bad[] = {156, 172, 192, 325, 333, 341};
    for (size_t i = 0; i < sizeof bad / sizeof(*bad); i++) {
        fixture4(b);
        put32(b + bad[i], UINT32_MAX);
        checksum2(b, n);
        write_fixture(dir, b, n);
        assert(!read_map(dir, 1, &m));
    }
    fixture4(b);
    put32(b + 164, UINT32_MAX);
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m));
    fixture4(b);
    put32(b + 20, 2);
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m));
    fixture4(b);
    b[n - 1] ^= 1;
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m));
    fixture4(b);
    b[n] = 0;
    checksum2(b, n + 1);
    write_fixture(dir, b, n + 1);
    assert(!read_map(dir, 1, &m));
    fixture4(b);
    put32(b + 196 + 80, UINT32_MAX);
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(!read_map(dir, 1, &m));
    fixture4(b);
    b[316] = 0;
    checksum2(b, n);
    write_fixture(dir, b, n);
    assert(read_map(dir, 1, &m));
    assert(!preview(&m));
    free(m.data);
    legacy_preview_only = false;
}

int main(void) {
    char path[] = "/tmp/zigma-map-formats-XXXXXX";
    assert(mkdtemp(path));
    int dir = open(path, O_RDONLY | O_DIRECTORY);
    assert(dir >= 0);
    unsigned char b[325];
    struct map m;
    for (unsigned v = 6; v <= 7; v++) {
        fixture(b, v);
        write_fixture(dir, b, sizeof b);
        assert(read_map(dir, 1, &m));
        assert(restore_format_supported(&map_profiles[1], &m, false) == (v == 6));
        assert(restore_format_supported(&map_profiles[1], &m, true));
        cJSON *p = preview(&m);
        assert(p);
        assert(!strcmp(string(p, "pixels"), "000180ff"));
        cJSON_Delete(p);
        free(m.data);
        write_fixture(dir, b, sizeof b - 1);
        assert(!read_map(dir, 1, &m));
        put32(b + 20, 2);
        write_fixture(dir, b, sizeof b);
        assert(!read_map(dir, 1, &m));
        fixture(b, v);
        put32(b + 196 + 4, 3);
        write_fixture(dir, b, sizeof b);
        assert(!read_map(dir, 1, &m));
        fixture(b, v);
        put32(b + 196 + 76, 5);
        write_fixture(dir, b, sizeof b);
        assert(!read_map(dir, 1, &m));
        fixture(b, v);
        b[316] = 0xf0;
        write_fixture(dir, b, sizeof b);
        assert(read_map(dir, 1, &m));
        assert(!preview(&m));
        free(m.data);
    }
    for (unsigned v = 5; v <= 8; v += 3) {
        fixture(b, v);
        write_fixture(dir, b, sizeof b);
        assert(!read_map(dir, 1, &m));
    }
    test_v2(dir);
    test_legacy(dir);
    test_v4(dir);
    unlinkat(dir, "MAP_1", 0);
    close(dir);
    rmdir(path);
    puts("Map formats 0/1 preview-only, 4 X-Style and 2/6/7: PASS");
    return 0;
}

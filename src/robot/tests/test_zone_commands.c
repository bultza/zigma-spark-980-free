#define msgsnd zone_test_msgsnd
#define ROOMS_RESPONSE_PATH room_receipt_path
static char room_receipt_path[] = "/tmp/room-ipc-test-XXXXXX";
#define main zones_cli_main
#include "../src/zigma_zones.c"
#undef main
#include <assert.h>
static int sends, fail_at = -1;
static long types[4];
static size_t sizes[4];
static unsigned char sent[4][4096];
static bool simulate_room;
static int edit_result, save_result;
static char room_cmds[4][32];

int zone_test_msgsnd(int q, const void *msg, size_t size, int flags) {
    assert(q == 123 && size <= 4096 && flags == IPC_NOWAIT && sends < 4);
    types[sends] = *(const long *)msg;
    sizes[sends] = size;
    memset(sent[sends], 0, 4096);
    memcpy(sent[sends], (const unsigned char *)msg + sizeof(long), size);
    if (simulate_room) {
        cJSON *body = cJSON_Parse((const char *)msg + sizeof(long));
        cJSON *cmd = cJSON_GetObjectItemCaseSensitive(body, "cmd");
        cJSON *extend = cJSON_GetObjectItemCaseSensitive(body, "extend");
        cJSON *id = cJSON_GetObjectItemCaseSensitive(extend, "zigma_request_id");
        assert(cJSON_IsString(cmd) && cJSON_IsString(id) && strlen(id->valuestring) >= 8);
        snprintf(room_cmds[sends], sizeof room_cmds[sends], "%s", cmd->valuestring);
        const char *response = !strcmp(cmd->valuestring, "req_zone_info") ? "zone_info_rsp"
                               : !strcmp(cmd->valuestring, "zone_merge")  ? "zone_merge_rsp"
                                                                          : "zone_save_rsp";
        int code = !strcmp(response, "zone_merge_rsp")  ? edit_result
                   : !strcmp(response, "zone_save_rsp") ? save_result
                                                        : 0;
        FILE *f = fopen(room_receipt_path, "wb");
        assert(f);
        fprintf(f, "{\"cmd\":\"%s\",\"zigma_request_id\":\"%s\",\"result_code\":%d}", response,
                id->valuestring, code);
        assert(!fclose(f));
        cJSON_Delete(body);
    }
    return sends++ == fail_at ? -1 : 0;
}

static uint32_t word(unsigned char *p) {
    uint32_t n;
    memcpy(&n, p, 4);
    return n;
}

static float real(unsigned char *p) {
    float n;
    memcpy(&n, p, 4);
    return n;
}

int main(void) {
    char receipt[] = "/tmp/room-response-test-XXXXXX";
    int receipt_fd = mkstemp(receipt);
    assert(receipt_fd >= 0);
    const char *reply =
        "{\"cmd\":\"zone_split_rsp\",\"zigma_request_id\":\"request-123\",\"result_code\":7}";
    assert(write(receipt_fd, reply, strlen(reply)) == (ssize_t)strlen(reply));
    close(receipt_fd);
    int result = -1;
    assert(rooms_response(receipt, "request-123", "zone_split_rsp", &result) && result == 7);
    assert(!rooms_response(receipt, "request-456", "zone_split_rsp", &result));
    assert(!rooms_response(receipt, "request-123", "zone_merge_rsp", &result));
    assert(!unlink(receipt));
    assert(zigma_spatial_pair_hashes(ZIGMA_ORIGINAL_APP_SHA, ZIGMA_ORIGINAL_NAV_SHA));
    assert(zigma_spatial_pair_hashes(ZIGMA_ISSUE04_APP_SHA, ZIGMA_ISSUE04_NAV_SHA));
    assert(zigma_spatial_pair_hashes(ZIGMA_UART_APP_SHA, ZIGMA_UART_NAV_SHA));
    assert(!zigma_spatial_pair_hashes(ZIGMA_ISSUE04_APP_SHA, ZIGMA_ORIGINAL_NAV_SHA));
    assert(!zigma_spatial_pair_hashes(ZIGMA_UART_APP_SHA, ZIGMA_ISSUE04_NAV_SHA));
    assert(!zigma_spatial_app_hash("unknown"));
    assert(zigma_room_pair_hashes(ZIGMA_ORIGINAL_APP_SHA, ZIGMA_ORIGINAL_NAV_SHA));
    assert(zigma_room_pair_hashes(ROOM_PURON_APP_SHA, ROOM_PURON_NAV_SHA));
    assert(zigma_room_pair_hashes(ROOM_ROBOJET_APP_SHA, ROOM_ROBOJET_NAV_SHA));
    assert(zigma_room_pair_hashes(ROOM_XSTYLE_APP_SHA, ROOM_XSTYLE_NAV_SHA));
    assert(!zigma_room_pair_hashes(ROOM_PURON_APP_SHA, ROOM_ROBOJET_NAV_SHA));
    assert(!zigma_room_pair_hashes(ROOM_ROBOJET_APP_SHA, ROOM_XSTYLE_NAV_SHA));
    assert(!zigma_spatial_pair_hashes(ROOM_XSTYLE_APP_SHA, ROOM_XSTYLE_NAV_SHA));
    assert(zigma_room_app_hash(ROOM_PURON_APP_SHA));
    assert(!zigma_room_app_hash("unknown"));
    assert(zones_profile_hash("8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c") ==
           3);
    assert(
        zones_navigation_hash("1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"));
    assert(zones_profile_hash("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc") ==
           1);
    assert(zones_refresh_pair("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc",
                              "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"));
    assert(!zones_refresh_pair("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc",
                               "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"));
    assert(!zones_refresh_pair("8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c",
                               "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"));
    assert(!zones_navigation_hash("unknown"));

    assert(zones_refresh_pair("8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c",
                              "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c"));
    assert(!zones_refresh_pair("8e323cfe110e4aa78d680b34c6c26a4276ada7869d58f49de64c0440fa551f6c",
                               "b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255"));
    assert(!zones_refresh_pair("4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a",
                               "f793e93abb85a1a7b1cbe8cec1f53b2c6d9aac7c21c8fb3b956f460fe693f88c"));
    assert(zones_refresh_pair("2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034",
                              "74781c54f9f95f30a2783d3a156fd47aaa5e40a16840ddd9281071e0c03317c6"));
    assert(!zones_refresh_pair("2431bc88d36cd71cb673be997706b5ca9cc0ed1ebd7b49b0d8e4546a93903034",
                               "unknown"));
    cJSON *empty = cJSON_CreateArray();
    const char *both = "{\"virtual_wall_info\":[{\"x\":[-4,20],\"y\":[30,-9]}]}";
    cJSON *issue04in = cJSON_Parse("[{\"x\":[-4,20],\"y\":[30,-9]},{\"x\":[1,2],\"y\":[3,4]}]");
    char *issue04wire = zigma_wall_payload(issue04in);
    assert(issue04wire &&
           !strcmp(issue04wire,
                   "{\"ProtocolVersion\":\"1.0\",\"cmd_origin\":\"app\","
                   "\"laser_wall_line_x\":[-4,20,1,2],\"laser_wall_line_y\":[30,-9,3,4]}"));
    free(issue04wire);
    cJSON_Delete(issue04in);
    issue04in = cJSON_CreateArray();
    issue04wire = zigma_wall_payload(issue04in);
    assert(issue04wire && strstr(issue04wire, "\"laser_wall_line_x\":[],\"laser_wall_line_y\":[]"));
    free(issue04wire);
    cJSON_Delete(issue04in);
    char *wallwire = issue15_zone_payload(empty, both);
    assert(wallwire);
    cJSON *walljson = cJSON_Parse(wallwire);
    free(wallwire);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(walljson, "laser_wall_line_x")) ==
           2);
    assert(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(walljson, "laser_wall_line_y"), 1)
               ->valueint == -9);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(walljson, "forbidden_zone_x")) == 0);
    cJSON_Delete(walljson);
    assert(!issue15_zone_payload(empty, "{\"virtual_wall_info\":[{\"x\":[1,1],\"y\":[2,2]}]}"));
    assert(!issue15_zone_payload(empty, "{\"virtual_wall_info\":[{\"x\":[1,2,3],\"y\":[2,3]}]}"));
    wallwire = issue15_zone_payload(empty, "{\"virtual_wall_info\":[]}");
    assert(wallwire && strstr(wallwire, "laser_wall_line_x"));
    free(wallwire);
    cJSON_Delete(empty);
    unsigned char message[4096];
    /* Expected bytes follow native type6 receiver: length/count/type/x/-y.
     * Unequal signed coordinates expose axis swaps and incorrect scaling. */
    cJSON *a = cJSON_Parse(
        "[{\"x\":[-4,-4,-20,-20],\"y\":[43,73,73,43],\"can_clean\":false,\"can_mop\":false},{\"x\":"
        "[28,28,-8,-8],\"y\":[50,81,81,50],\"can_clean\":true,\"can_mop\":false}]");
    zones_native_message(a, message);
    assert(!zones_send(2, 123, a, "unused"));
    assert(sends == 2 && types[0] == 6 && types[1] == 16 && !memcmp(sent[0], message, 4096));
    for (int j = 0; j < 4096; j++)
        assert(!sent[1][j]);
    sends = 0;
    const char *legacy = "{\"ProtocolVersion\":\"1.0\",\"forbidden_zone_info\":[]}";
    assert(!zones_send(1, 123, a, legacy));
    assert(sends == 1 && types[0] == 1 && !strcmp((char *)sent[0], legacy));
    sends = 0;
    assert(zones_send(0, 123, a, legacy) && !sends);
    assert(word(message) == 80 && word(message + 4) == 2 && word(message + 8) == 3 &&
           word(message + 44) == 1);
    assert(real(message + 12) == -4 && real(message + 16) == -43 && real(message + 20) == -4 &&
           real(message + 24) == -73);
    assert(real(message + 48) == 28 && real(message + 52) == -50 && real(message + 72) == -8 &&
           real(message + 76) == -50);
    for (int i = 80; i < 4096; i++)
        assert(message[i] == 0);
    /* Edit only the second zone, preserving the first native polygon. */
    unsigned char first[36];
    memcpy(first, message + 8, 36);
    cJSON *z = cJSON_GetArrayItem(a, 1);
    cJSON_ReplaceItemInArray(cJSON_GetObjectItemCaseSensitive(z, "x"), 0, cJSON_CreateNumber(30));
    cJSON_ReplaceItemInObjectCaseSensitive(z, "can_clean", cJSON_CreateFalse());
    cJSON_ReplaceItemInObjectCaseSensitive(z, "can_mop", cJSON_CreateTrue());
    zones_native_message(a, message);
    assert(!memcmp(first, message + 8, 36) && word(message + 44) == 2 && real(message + 48) == 30);
    cJSON_ReplaceItemInObjectCaseSensitive(z, "can_clean", cJSON_CreateTrue());
    zones_native_message(a, message);
    assert(word(message + 44) == 0 && !memcmp(first, message + 8, 36));
    cJSON_DeleteItemFromArray(a, 1);
    zones_native_message(a, message);
    assert(word(message) == 44 && word(message + 4) == 1 && !memcmp(first, message + 8, 36));
    cJSON_DeleteItemFromArray(a, 0);
    zones_native_message(a, message);
    assert(word(message) == 8 && word(message + 4) == 0);
    for (int i = 8; i < 4096; i++)
        assert(message[i] == 0);
    /* RoboJet must send flat legacy JSON, never a 36-byte native record.
     * Empty array deletes polygons only: wall keys must remain absent. */
    sends = 0;
    assert(!zones_send(3, 123, a, "unused") && sends == 1 && types[0] == 1);
    unsigned char expected[4096];
    memcpy(expected, sent[0], 4096);
    sends = 0;
    assert(!zones_send(4, 123, a, "unused") && sends == 1 && types[0] == 1 &&
           !memcmp(expected, sent[0], 4096));
    cJSON *legacy_json = cJSON_Parse((char *)sent[0]);
    assert(legacy_json);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(legacy_json, "forbidden_zone_x")) ==
           0);
    assert(!cJSON_GetObjectItemCaseSensitive(legacy_json, "laser_wall_line_x"));
    cJSON_Delete(legacy_json);
    cJSON *quad = cJSON_Parse(
        "{\"x\":[-4,-4,20,20],\"y\":[43,73,73,43],\"can_clean\":false,\"can_mop\":false}");
    cJSON_AddItemToArray(a, quad);
    sends = 0;
    assert(!zones_send(3, 123, a, "unused"));
    legacy_json = cJSON_Parse((char *)sent[0]);
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(legacy_json, "forbidden_zone_x")) ==
           4);
    assert(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(legacy_json, "forbidden_zone_y"), 0)
               ->valueint == 43); /* App negates Y exactly once. */
    assert(!cJSON_GetObjectItemCaseSensitive(legacy_json, "forbidden_zone_info"));
    cJSON_Delete(legacy_json);
    cJSON_ReplaceItemInObjectCaseSensitive(quad, "can_mop", cJSON_CreateTrue());
    sends = 0;
    assert(zones_send(3, 123, a, "unused") && sends == 0);

    /* X-Style sends the binary unclassified format directly to navigation. */
    assert(zones_profile_hash("c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6") ==
           5);
    assert(zones_refresh_pair("c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6",
                              "dc9fb51d8858cdd83856faf0ab889edb588c0ded3a39f6b70b27aafbe4fcfade"));
    assert(!zones_refresh_pair("c825795178830ba5097d40c26d9ca0cea37b4b5f3a4b11b582fbb6b4058bb1b6",
                               "unknown"));
    sends = 0;
    assert(zones_send(5, 123, a, both) && !sends); /* Unsupported mop-only class. */
    cJSON_ReplaceItemInObjectCaseSensitive(quad, "can_mop", cJSON_CreateFalse());
    sends = 0;
    assert(!zones_send(5, 123, a, both) && sends == 3 && types[0] == 5 && types[1] == 6 &&
           types[2] == 16);
    assert(sizes[0] == 4096 && sizes[1] == 4096 && sizes[2] == 4096);
    assert(word(sent[0]) == 24 && word(sent[0] + 4) == 1 && real(sent[0] + 8) == -4 &&
           real(sent[0] + 12) == -30 && real(sent[0] + 20) == 9);
    assert(word(sent[1]) == 40 && word(sent[1] + 4) == 1 && real(sent[1] + 8) == -4 &&
           real(sent[1] + 12) == -43 && real(sent[1] + 32) == 20);
    sends = 0;
    assert(!zones_send(5, 123, a, "{}") && sends == 2 && types[0] == 6 &&
           types[1] == 16); /* Missing walls preserve. */
    sends = 0;
    assert(zones_send(5, 123, a, "{\"virtual_wall_info\":null}") && !sends);
    sends = 0;
    fail_at = 1;
    assert(zones_send(5, 123, a, both) && sends == 3 &&
           types[2] == 16); /* Partial dispatch still requests readback. */
    sends = 0;
    fail_at = 0;
    assert(zones_send(5, 123, a, both) && sends == 1);
    sends = 0;
    fail_at = 2;
    assert(zones_send(5, 123, a, both) && sends == 3);
    fail_at = -1;
    cJSON_ReplaceItemInArray(cJSON_GetObjectItemCaseSensitive(quad, "x"), 0,
                             cJSON_CreateNumber(-4.5));
    sends = 0;
    assert(!zones_send(5, 123, a, "{\"virtual_wall_info\":[{\"x\":[0.25,2],\"y\":[-3.5,4]}]}") &&
           real(sent[0] + 8) == 0.25 && real(sent[0] + 12) == 3.5 && real(sent[1] + 8) == -4.5);
    cJSON_DeleteItemFromArray(a, 0);
    sends = 0;
    assert(!zones_send(5, 123, a, "{\"virtual_wall_info\":[]}") && sends == 3 &&
           word(sent[0]) == 8 && word(sent[1]) == 8 && word(sent[0] + 4) == 0 &&
           word(sent[1] + 4) == 0);
    cJSON_Delete(a);
    assert(zones_profile_hash("784fbcda505db72675bf01a82f5b02f6eca8cb313a7916176ed7bbf10d7dd912") ==
           2);
    assert(zones_profile_hash("4cf0709919f0e894a5d3ed1c60ca9d6bf11d7c47120077e23f6c13902c5d9a9a") ==
           1);
    assert(!zones_profile_hash("unknown"));
    assert(
        zones_navigation_hash("b10fc7b48d1bdb990a2c37b82f7d45fa4fd7358f428f42d58ae885aca2970255"));
    assert(
        zones_navigation_hash("6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d8"));
    assert(
        !zones_navigation_hash("6b7b11091132e75d9787abd59a8ac4f758da3732cccf86dc5702e99bd772a5d9"));
    assert(zones_profile_hash("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc") ==
           1);
    assert(zones_refresh_pair("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc",
                              "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"));
    assert(!zones_refresh_pair("ce4c823597b34578bbdd4f95510e2a65c53cbc802cf285f2815fc97a7326f7fc",
                               "1b2751efd2a4d5afc208fce099401d90c581f0cec41cfe440e9a39d519ece664"));
    assert(!zones_refresh_pair("8084000b686d071f8f0590448087ff88d71deee3e55e772c86d41f27d704516c",
                               "188bef9d3b7a22d93c4a6b2df414fac94441139806e850cb41a1cc8bd14d8607"));
    assert(!zones_navigation_hash("unknown"));
    int room_file = mkstemp(room_receipt_path);
    assert(room_file >= 0);
    close(room_file);
    simulate_room = true;
    sends = 0;
    assert(rooms_edit(123, "{\"cmd\":\"zone_merge\",\"extend\":{}}") == 0);
    assert(sends == 3 && types[0] == 11 && types[1] == 11 && types[2] == 11);
    assert(!strcmp(room_cmds[0], "req_zone_info") && !strcmp(room_cmds[1], "zone_merge") &&
           !strcmp(room_cmds[2], "save_zone_info"));
    sends = 0;
    edit_result = -4;
    assert(rooms_edit(123, "{\"cmd\":\"zone_merge\",\"extend\":{}}") == 3);
    assert(sends == 2);
    sends = 0;
    edit_result = 0;
    save_result = 5;
    assert(rooms_edit(123, "{\"cmd\":\"zone_merge\",\"extend\":{}}") == 4);
    assert(sends == 3);
    simulate_room = false;
    assert(!unlink(room_receipt_path));
    puts("Zone native edit/delete/empty framing, signed grid coordinates, restrictions and exact "
         "profile selection, correlated room edit/save sequence: PASS");
    return 0;
}

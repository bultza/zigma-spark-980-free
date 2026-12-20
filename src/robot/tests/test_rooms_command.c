/* Room message encoder: exact factory JSON, strict argument validation. */
#include <stdarg.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/zigma_rooms_command.h"

static int encode(long *type, char *text, int argc, ...) {
    char *argv[24];
    va_list ap;
    va_start(ap, argc);
    for (int i = 0; i < argc; i++)
        argv[i] = va_arg(ap, char *);
    va_end(ap);
    return rooms_message(argc, argv, type, text, 4096);
}

int main(void) {
    long type = 0;
    char text[4096];

    /* split ID X1 Y1 X2 Y2 -> split_line_x [X1,X2], split_line_y [Y1,Y2] */
    assert(!encode(&type, text, 6, "split", "2", "40", "-10", "40", "-60"));
    assert(type == 11);
    assert(!strcmp(text,
                   "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"zone_split\",\"data\":[{\"room_id\":2,"
                   "\"split_line_x\":[40,40],\"split_line_y\":[-10,-60]}],\"extend\":{}}"));
    assert(encode(&type, text, 6, "split", "2", "40", "-10", "40", "-10") == 2); /* zero length */
    assert(encode(&type, text, 6, "split", "256", "0", "0", "1", "1") == 2);     /* id range */
    assert(encode(&type, text, 6, "split", "1", "0", "0", "1", "200001") == 2);  /* units */
    assert(encode(&type, text, 5, "split", "1", "0", "0", "1") == 2);            /* arity */
    assert(encode(&type, text, 6, "split", "1", "0x1", "0", "1", "1") == 2);     /* decimal only */

    assert(!encode(&type, text, 3, "merge", "2", "3"));
    assert(type == 11);
    assert(!strcmp(text, "{\"ProtocolVersion\":\"1.0\",\"cmd\":\"zone_merge\",\"data\":[{"
                         "\"merge_room_ids\":[2,3]}],\"extend\":{}}"));
    assert(encode(&type, text, 3, "merge", "2", "2") == 2);
    assert(encode(&type, text, 3, "merge", "-1", "2") == 2);

    assert(!encode(&type, text, 3, "clean", "3:1", "5:2"));
    assert(type == 1);
    assert(!strcmp(text,
                   "{\"ProtocolVersion\":\"1.0\",\"selected_zone\":[{\"room_id\":3,\"times\":1},"
                   "{\"room_id\":5,\"times\":2}],\"cmd_origin\":\"app\"}"));
    assert(encode(&type, text, 3, "clean", "3:1", "3:2") == 2); /* duplicate room */
    assert(encode(&type, text, 2, "clean", "3:4") == 2);        /* times 1..3 */
    assert(encode(&type, text, 2, "clean", "3") == 2);          /* missing times */
    assert(encode(&type, text, 1, "clean") == 2);
    char *many[18] = {"clean"};
    char ids[17][8];
    for (int i = 0; i < 17; i++) {
        snprintf(ids[i], sizeof ids[i], "%d:1", i);
        many[i + 1] = ids[i];
    }
    assert(rooms_message(17, many, &type, text, sizeof text) == 0); /* 16 rooms */
    assert(rooms_message(18, many, &type, text, sizeof text) == 2); /* 17 rooms */

    assert(encode(&type, text, 1, "detect") == 2);
    assert(encode(&type, text, 0) == 2);
    puts("Rooms command encoder: PASS");
    return 0;
}

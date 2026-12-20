/* Wall readback is converted from the vendor's map IPC payload, never memory. */
#define main observer_program_main
#include "../src/zigma_observe.c"
#undef main
#include <assert.h>

int main(void) {
    cJSON *map = cJSON_Parse("{\"map_id\":\"floor-a\",\"map_origin\":[10,20],"
                             "\"zones\":[{\"kind\":\"forbidden\"}]}");
    cJSON *reply = cJSON_Parse("{\"map_id\":\"floor-a\","
                               "\"laser_wall_line_x\":[1,2],"
                               "\"laser_wall_line_y\":[-3,4]}");
    assert(issue04_walls_from_report(map, reply));
    cJSON *zones = get(map, "zones"), *wall = cJSON_GetArrayItem(zones, 0),
          *point = cJSON_GetArrayItem(get(wall, "points"), 0);
    assert(cJSON_GetArraySize(zones) == 2);
    assert(!strcmp(get(wall, "kind")->valuestring, "virtual_wall"));
    assert(get(point, "x")->valuedouble == 11 && get(point, "y")->valuedouble == 17);
    assert(!strcmp(get(wall, "source")->valuestring, "local_core_ipc"));
    cJSON_Delete(map);
    cJSON_Delete(reply);

    map = cJSON_Parse("{\"map_id\":\"floor-a\",\"map_origin\":[0,0],\"zones\":[]}");
    reply = cJSON_Parse("{\"map_id\":\"floor-b\","
                        "\"laser_wall_line_x\":[],\"laser_wall_line_y\":[]}");
    assert(!issue04_walls_from_report(map, reply));
    cJSON_ReplaceItemInObjectCaseSensitive(reply, "map_id", cJSON_CreateString("floor-a"));
    assert(issue04_walls_from_report(map, reply));
    assert(cJSON_GetArraySize(get(map, "zones")) == 0);
    cJSON_Delete(map);
    cJSON_Delete(reply);
    puts("Issue04 wall IPC readback, map identity and empty wall list: PASS");
    return 0;
}

#define main core_program_main
#include "../src/zigma_core.c"
#undef main
#include <assert.h>

int main(void) {
    char dir[] = "/tmp/core-raw-XXXXXX";
    assert(mkdtemp(dir));
    runtime = dir;
    cJSON *in = cJSON_Parse("{\"WorkStatus\":\"Standby\",\"BatteryLevel\":75,\"CleanArea\":123,"
                            "\"CleanTime\":45,\"ErrorInfo\":\"NoError\"}");
    status_message(in);
    assert(!io_failed);
    assert(cJSON_IsTrue(get(reported_status, "complete_status_report")));
    assert(get(reported_status, "vendor_clean_area_raw")->valueint == 123 &&
           get(reported_status, "vendor_clean_time_raw")->valueint == 45);
    cJSON *partial = cJSON_Parse("{\"BatteryLevel\":74}");
    status_message(partial);
    assert(!cJSON_IsTrue(get(reported_status, "complete_status_report")));
    assert(get(reported_status, "vendor_clean_time_raw")->valueint == 45);
    cJSON_SetNumberValue(get(in, "CleanTime"), -1);
    status_message(in);
    assert(!cJSON_IsTrue(get(reported_status, "complete_status_report")));
    cJSON_SetNumberValue(get(in, "CleanTime"), 45);
    cJSON_SetNumberValue(get(in, "BatteryLevel"), 101);
    status_message(in);
    assert(!cJSON_IsTrue(get(reported_status, "complete_status_report")));
    cJSON_Delete(partial);
    cJSON_Delete(in);
    cJSON_Delete(reported_status);
    reported_status = NULL;
    cJSON *reply = cJSON_Parse("{\"cmd\":\"zone_split_rsp\",\"result_code\":0,"
                               "\"extend\":{\"zigma_request_id\":\"request-123\"},"
                               "\"room_zone_info\":[1]}");
    room_response(reply);
    cJSON_Delete(reply);
    char receipt[256];
    snprintf(receipt, sizeof receipt, "%s/room-response.json", dir);
    FILE *f = fopen(receipt, "r");
    assert(f);
    char buf[2048] = {0};
    assert(fread(buf, 1, sizeof buf - 1, f) > 0);
    fclose(f);
    assert(strstr(buf, "request-123") && strstr(buf, "zone_split_rsp") &&
           !strstr(buf, "room_zone_info"));
    reply = cJSON_Parse("{\"cmd\":\"zone_split_rsp\",\"result_code\":0}");
    room_response(reply);
    cJSON_Delete(reply);
    assert(!unlink(receipt));
    cJSON *map = cJSON_Parse("{\"laser_wall_line_x\":[1,2],"
                             "\"laser_wall_line_y\":[3,4],\"forbidden_zone_info\":[]}");
    spatial(map);
    cJSON_Delete(map);
    map = cJSON_Parse("{\"MapData\":\"AA==\",\"map_id\":\"floor-a\"}");
    spatial(map);
    cJSON_Delete(map);
    char walls[256];
    snprintf(walls, sizeof walls, "%s/wall-config.json", dir);
    f = fopen(walls, "r");
    assert(f);
    memset(buf, 0, sizeof buf);
    assert(fread(buf, 1, sizeof buf - 1, f) > 0);
    fclose(f);
    assert(strstr(buf, "floor-a") && strstr(buf, "laser_wall_line_x") &&
           strstr(buf, "forbidden_zone_info"));
    cJSON *geometry = cJSON_Parse("{\"map_id\":\"floor-a\","
                                  "\"room_zone_info\":[{\"room_id\":2}]}");
    room_geometry(geometry);
    cJSON_Delete(geometry);
    char rooms_file[256];
    snprintf(rooms_file, sizeof rooms_file, "%s/room-snapshot.json", dir);
    assert(access(rooms_file, F_OK) == 0);
    map = cJSON_Parse("{\"CUploadRecord\":true,\"MapData\":\"AA==\","
                      "\"map_id\":\"old-floor\",\"laser_wall_line_x\":[],"
                      "\"laser_wall_line_y\":[]}");
    spatial(map);
    cJSON_Delete(map);
    assert(access(rooms_file, F_OK) == 0 && access(walls, F_OK) == 0);
    f = fopen(walls, "r");
    assert(f);
    memset(buf, 0, sizeof buf);
    assert(fread(buf, 1, sizeof buf - 1, f) > 0);
    fclose(f);
    assert(strstr(buf, "floor-a") && !strstr(buf, "old-floor"));
    char record_spatial[256];
    snprintf(record_spatial, sizeof record_spatial, "%s/record-spatial.json", dir);
    assert(!unlink(record_spatial));
    map = cJSON_Parse("{\"laser_wall_line_x\":[],\"laser_wall_line_y\":[],"
                      "\"forbidden_zone_info\":[]}");
    spatial(map);
    cJSON_Delete(map);
    assert(access(rooms_file, F_OK) == 0);
    map = cJSON_Parse("{\"MapData\":\"AA==\",\"map_id\":\"floor-b\"}");
    spatial(map);
    cJSON_Delete(map);
    assert(access(walls, F_OK) != 0);
    assert(access(rooms_file, F_OK) != 0);
    char spatial_file[256], raster_file[256];
    snprintf(spatial_file, sizeof spatial_file, "%s/spatial.json", dir);
    snprintf(raster_file, sizeof raster_file, "%s/raster.json", dir);
    assert(!unlink(spatial_file) && !unlink(raster_file));
    char file[256];
    snprintf(file, sizeof file, "%s/status.json", dir);
    assert(!unlink(file) && !rmdir(dir));
    puts("Raw status and correlated room response receipts: PASS");
    return 0;
}

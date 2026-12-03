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
    char file[256];
    snprintf(file, sizeof file, "%s/status.json", dir);
    assert(!unlink(file) && !rmdir(dir));
    puts("Raw counters and complete/partial/invalid native status receipts: PASS");
    return 0;
}

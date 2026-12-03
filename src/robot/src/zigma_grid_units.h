#ifndef ZIGMA_GRID_UNITS_H
#define ZIGMA_GRID_UNITS_H
#include <math.h>
#include <string.h>
#include "cJSON.h"

/* Issue15 app JSON uses the native 5-cm control grid. Navigation receiver
 * 0x219dbe loads 0.05 from 0x21a090. X-Style rectangle receiver
 * 0x70a04 loads the same scale from 0x70cd8. Raster resolution is independent. */
static double zigma_control_scale(const cJSON *map) {
    const cJSON *source = cJSON_GetObjectItemCaseSensitive(map, "source");
    if (!cJSON_IsString(source) || (strcmp(source->valuestring, "issue15_navigation_cache") &&
                                    strcmp(source->valuestring, "xstyle_navigation_cache")))
        return 1;
    const cJSON *res = cJSON_GetObjectItemCaseSensitive(map, "resolution_m");
    if (!cJSON_IsNumber(res) || !isfinite(res->valuedouble) || res->valuedouble < 0.001 ||
        res->valuedouble > 1)
        return NAN;
    double scale = res->valuedouble / 0.05, nearest = round(scale);
    return fabs(scale - nearest) < 1e-6 ? nearest : scale;
}
#endif

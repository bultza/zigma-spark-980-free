/* Editable deployment label must not participate in component integrity. */
#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    char folder[] = "/tmp/zigma-release-XXXXXX";
    assert(mkdtemp(folder));
    char manifest[512], label[512], component[512], factory[512];
    snprintf(manifest, sizeof(manifest), "%s/release.json", folder);
    snprintf(label, sizeof(label), "%s/installer-version.txt", folder);
    snprintf(component, sizeof(component), "%s/component", folder);
    snprintf(factory, sizeof(factory), "%s/factory-version", folder);
    release_file = manifest;
    installer_version_file = label;
    factory_version_file = factory;
    FILE *f = fopen(component, "w");
    assert(f);
    fputs("component", f);
    fclose(f);
    char sha[65];
    assert(release_digest(component, sha));
    f = fopen(manifest, "w");
    assert(f);
    fprintf(
        f, "{\"items\":[{\"name\":\"test\",\"path\":\"%s\",\"sha256\":\"%s\",\"version\":\"V1\"}]}",
        component, sha);
    fclose(f);
    cJSON *o = release_view();
    assert(cJSON_IsNull(get(o, "installer_version")));
    assert(cJSON_IsNull(get(o, "app_server_version")));
    assert(cJSON_IsNull(get(o, "app_afw_version")));
    cJSON_Delete(o);
    f = fopen(factory, "w");
    assert(f);
    fputs("app.afw:       4.05.50\napp_server:    V3.0.6 22/11/8\n", f);
    fclose(f);
    const char *values[] = {"v1.1-rc20", "manually changed <img src=x onerror=alert(1)>"};
    for (unsigned i = 0; i < 2; i++) {
        f = fopen(label, "w");
        assert(f);
        fprintf(f, "%s\n", values[i]);
        fclose(f);
        o = release_view();
        assert(!strcmp(str(o, "installer_version", ""), values[i]));
        assert(!strcmp(str(o, "app_server_version", ""), "V3.0.6 22/11/8"));
        assert(!strcmp(str(o, "app_afw_version", ""), "4.05.50"));
        cJSON *items = get(o, "items");
        assert(cJSON_GetArraySize(items) == 1);
        assert(!strcmp(str(cJSON_GetArrayItem(items, 0), "status", ""), "verified"));
        cJSON_Delete(o);
    }
    unlink(label);
    unlink(factory);
    unlink(manifest);
    unlink(component);
    rmdir(folder);
    puts("PASS: installer and factory versions stay informational and independent of verified components");
    return 0;
}

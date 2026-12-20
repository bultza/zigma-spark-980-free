#define main agent_program_main
#include "../src/zigma_agent.c"
#undef main
#include <assert.h>

int main(void) {
    cJSON *ok = strict_json("{\"version\":1,\"code\":[\"alice\",\"bob-1\"],\"firmware\":[],\"issues\":[]}");
    assert(ok);
    assert(credit_names(ok, "code"));
    assert(credit_names(ok, "firmware"));
    assert(credit_names(ok, "issues"));
    cJSON_Delete(ok);
    cJSON *bad = strict_json("{\"code\":[\"<script>\"]}");
    assert(bad && !credit_names(bad, "code"));
    cJSON_Delete(bad);
    bad = strict_json("{\"code\":[\"Alice\",\"alice\"]}");
    assert(bad && !credit_names(bad, "code"));
    cJSON_Delete(bad);
    assert(!strict_json("{\"code\":[],\"code\":[]}"));
    puts("PASS: credits usernames and duplicate JSON keys are rejected");
    return 0;
}

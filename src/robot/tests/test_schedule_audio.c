#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include "cJSON.h"

static const char *str(cJSON *job, const char *key, const char *fallback) {
    cJSON *value = cJSON_GetObjectItemCaseSensitive(job, key);
    return cJSON_IsString(value) ? value->valuestring : fallback;
}
#include "../src/zigma_schedule_commands.h"

static void check_shell_argument(const char *command, const char *expected) {
    const char *player = strstr(command, SCHEDULE_PLAYER);
    assert(player);
    char probe[1400], actual[300];
    snprintf(probe, sizeof probe, "%.*sprintf '%%s' %s", (int)(player - command), command,
             player + strlen(SCHEDULE_PLAYER));
    FILE *pipe = popen(probe, "r");
    assert(pipe);
    size_t n = fread(actual, 1, sizeof actual - 1, pipe);
    actual[n] = 0;
    assert(pclose(pipe) == 0);
    assert(!strcmp(actual, expected));
}

int main(void) {
    char command[1300];
    cJSON *job = cJSON_CreateObject();
    cJSON_AddStringToObject(job, "action", "play_song");
    assert(schedule_extra(job));
    cJSON_Delete(job);
    assert(schedule_command_valid("/root/bin/example"));
    char quoted[32];
    schedule_quote(quoted, "a'b");
    assert(!strcmp(quoted, "'a'\\''b'"));
    cJSON *songs = schedule_song_list();
    assert(cJSON_IsArray(songs));
    cJSON_Delete(songs);
    assert(schedule_audio_file("59.mp3"));
    assert(schedule_audio_file("/tmp/today's song 100%.MP3"));
    assert(schedule_audio_file("/root/voice/alert.wav"));
    assert(!schedule_audio_file("../voice/alert.mp3"));
    assert(!schedule_audio_file("/tmp/alert.mp3\nreboot"));
    assert(!schedule_audio_file("/tmp/alert.mp3\r"));
    assert(!schedule_audio_file("/tmp/alert.txt"));
    char too_long[262];
    memset(too_long, 'a', sizeof too_long);
    too_long[0] = '/';
    memcpy(too_long + sizeof too_long - 5, ".mp3", 5);
    assert(!schedule_audio_file(too_long));

    schedule_audio_command(command, sizeof command, "59.mp3");
    assert(!strcmp(command, SCHEDULE_PLAYER " " SCHEDULE_SONGS "/59.mp3"));
    schedule_audio_command(command, sizeof command, "/tmp/today's song 100%.MP3");
    assert(!strcmp(command, "p=$(printf '\\045'); " SCHEDULE_PLAYER
                            " \"/tmp/today's song 100$p.MP3\""));
    assert(!strchr(command, '%'));
    check_shell_argument(command, "/tmp/today's song 100%.MP3");
    schedule_audio_command(command, sizeof command, "/tmp/alert;$(reboot).wav");
    assert(!strcmp(command, SCHEDULE_PLAYER " \"/tmp/alert;\\$(reboot).wav\""));
    check_shell_argument(command, "/tmp/alert;$(reboot).wav");
    schedule_audio_command(command, sizeof command, "/tmp/a\"b`c\\d.wav");
    check_shell_argument(command, "/tmp/a\"b`c\\d.wav");
    puts("schedule audio paths PASS");
    return 0;
}

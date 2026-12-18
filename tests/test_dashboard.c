#include "dashboard.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    /* Render synthetic edge cases into an anonymous file, never a live log. */
    FILE *capture = tmpfile();
    assert(capture && !fflush(stdout));
    int original = dup(STDOUT_FILENO);
    assert(original >= 0 && dup2(fileno(capture), STDOUT_FILENO) >= 0);

    Config cfg = {.persistence=5, .interval=1, .filesystem="/", .log_path="test.log"};
    Dashboard view = {.number=1, .uptime="N/A"};
    view.memory.swap.valid = true;
    view.alerts[CPU].level = WARNING;
    view.before[CPU] = WARNING;
    assert(render_dashboard((Display){0}, &cfg, &view));

    Process row = {.pid=25, .name="abcdefghijklmnopqrst-more", .state='S'};
    view.scan_valid = true;
    view.visible = view.count = 1;
    view.rows[0] = &row;
    view.number++;
    view.alerts[CPU] = (AlertState){.verified=true};
    view.readings[CPU] = (Reading){.valid=true, .percent=0};
    view.alerts[RAM] = (AlertState){.level=CRITICAL, .verified=true};
    view.readings[RAM] = (Reading){.valid=true, .percent=100};
    assert(render_dashboard((Display){0}, &cfg, &view));

    assert(dup2(original, STDOUT_FILENO) >= 0 && !close(original));
    assert(!fseek(capture, 0, SEEK_SET));
    char output[4096] = {0};
    size_t n = fread(output, 1, sizeof output - 1, capture);
    assert(n && feof(capture) && !ferror(capture) && !fclose(capture));
    assert(!strchr(output, '\033') && strstr(output, "SWAP  Disabled"));
    assert(strstr(output, "CPU   N/A") && strstr(output, "Process scan unavailable"));
    assert(strstr(output, "WARNING (unverified)") && strstr(output, "WARNING -> NORMAL"));
    assert(strstr(output, "NORMAL -> CRITICAL") && strstr(output, "Top process unavailable"));
    assert(strstr(output, "[--------------------]") && strstr(output, "[####################]"));
    assert(strstr(output, "abcdefghijklmnopqrst") && !strstr(output, "-more"));
    puts("PASS: dashboard edge cases, bars, truncation and recovery");
}

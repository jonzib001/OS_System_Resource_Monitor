#include "system_info.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/sysinfo.h>

/* The linker redirects only this test executable's sysinfo calls. */
int __wrap_sysinfo(struct sysinfo *info)
{
    (void)info;
    return -1;
}

int main(void)
{
    char text[40];
    assert(format_uptime(0, text, sizeof text) && !strcmp(text, "0d 00:00:00"));
    assert(format_uptime(86399, text, sizeof text) && !strcmp(text, "0d 23:59:59"));
    assert(format_uptime(93784, text, sizeof text) && !strcmp(text, "1d 02:03:04"));
    assert(!format_uptime(123, text, 4));
    uint64_t seconds = 42;
    assert(!read_uptime(&seconds) && seconds == 42);
    puts("PASS: uptime formatting and failed sysinfo");
}

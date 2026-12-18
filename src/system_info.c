#include "system_info.h"
#include <inttypes.h>
#include <stdio.h>
#include <sys/sysinfo.h>

bool read_uptime(uint64_t *seconds)
{
    struct sysinfo info;
    if (sysinfo(&info) < 0 || info.uptime < 0)
        return false;
    *seconds = (uint64_t)info.uptime;
    return true;
}

bool format_uptime(uint64_t seconds, char *buffer, size_t capacity)
{
    int n = snprintf(buffer, capacity, "%" PRIu64 "d %02u:%02u:%02u",
                     seconds / 86400, (unsigned)(seconds / 3600 % 24),
                     (unsigned)(seconds / 60 % 60), (unsigned)(seconds % 60));
    return n >= 0 && (size_t)n < capacity;
}

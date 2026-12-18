#include "cpu.h"
#include "utils.h"
#include <string.h>

CpuSnapshot parse_cpu(const char *text)
{
    CpuSnapshot sample = {0};
    if (strncmp(text, "cpu", 3) != 0)
        return sample;
    const char *p = text + 3;
    size_t count = 0;
    while (*p == ' ' || *p == '\t') {
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p == '\n' || !*p)
            break;
        uint64_t number;
        if (!parse_uint(&p, &number))
            return sample;
        /* Guest time is already part of user and nice time. */
        if (count < CPU_FIELDS)
            sample.ticks[count] = number;
        ++count;
    }
    sample.valid = count >= CPU_FIELDS && (*p == '\n' || !*p);
    return sample;
}

CpuSnapshot read_cpu(void)
{
    char text[1024 * 1024];
    if (!read_text("/proc/stat", text, sizeof text))
        return (CpuSnapshot){0};
    return parse_cpu(text);
}

CpuUsage cpu_usage(const CpuSnapshot *previous, const CpuSnapshot *current)
{
    CpuUsage unavailable = {0};
    if (!previous || !current || !previous->valid || !current->valid)
        return unavailable;

    uint64_t total = 0, idle = 0;
    for (int i = 0; i < CPU_FIELDS; ++i) {
        if (current->ticks[i] < previous->ticks[i])
            return unavailable;
        uint64_t delta = current->ticks[i] - previous->ticks[i];
        if (delta > UINT64_MAX - total)
            return unavailable;
        total += delta;
        if (i == IDLE || i == IOWAIT)
            idle += delta;
    }
    if (total == 0 || idle > total)
        return unavailable;
    return (CpuUsage){true, 100.0 * (total - idle) / total};
}

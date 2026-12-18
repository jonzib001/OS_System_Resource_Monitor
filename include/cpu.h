#ifndef CPU_H
#define CPU_H
#include <stdbool.h>
#include <stdint.h>

enum { USER, NICE, SYSTEM, IDLE, IOWAIT, IRQ, SOFTIRQ, STEAL, CPU_FIELDS };
typedef struct {
    uint64_t ticks[CPU_FIELDS];
    bool valid;
} CpuSnapshot;

typedef struct {
    bool valid;
    double percent;
} CpuUsage;

CpuSnapshot parse_cpu(const char *text);
CpuSnapshot read_cpu(void);
CpuUsage cpu_usage(const CpuSnapshot *previous, const CpuSnapshot *current);
#endif

#ifndef PROCESS_H
#define PROCESS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

typedef struct {
    int pid;
    char name[64], state;
    uint64_t user_ticks, system_ticks, start_ticks, rss_bytes;
    struct timespec sampled;
    bool time_valid, rss_valid, cpu_valid, ram_valid;
    double cpu_percent, ram_percent;
} Process;

/* The snapshot owns its PID-sorted array. Release it with free_snapshot. */
typedef struct {
    Process *rows;
    size_t count;
    bool valid;
} ProcessSnapshot;

typedef enum { BY_CPU, BY_RSS } ProcessOrder;

bool parse_process(const char *text, long page_size, Process *out);
ProcessSnapshot scan_processes(void);
void free_snapshot(ProcessSnapshot *snapshot);
void measure_processes(ProcessSnapshot *current, const ProcessSnapshot *previous,
                       long ticks_per_second, uint64_t total_kib);
/* Borrowed pointers remain valid until the snapshot is freed. */
size_t top_processes(const ProcessSnapshot *snapshot, ProcessOrder order,
                     const Process **top, size_t limit);
#endif

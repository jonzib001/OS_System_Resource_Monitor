#ifndef MEMORY_H
#define MEMORY_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool valid;
    uint64_t total_kib, available_kib, used_kib;
    double percent;
} Capacity;

typedef struct {
    Capacity ram, swap;
} Memory;

Memory parse_memory(const char *text);
Memory read_memory(void);
#endif

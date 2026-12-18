#ifndef DISK_H
#define DISK_H
#include <stdbool.h>
#include <stdint.h>
#include <sys/statvfs.h>

typedef struct {
    bool valid;
    uint64_t total_bytes, free_bytes, available_bytes, used_bytes;
    double percent;
} Disk;

Disk disk_capacity(const struct statvfs *info);
Disk read_disk(const char *path);
#endif

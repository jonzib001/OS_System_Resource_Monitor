#include "disk.h"

Disk disk_capacity(const struct statvfs *info)
{
    Disk disk = {0};
    uint64_t size = info->f_frsize ? info->f_frsize : info->f_bsize;
    if (!size || info->f_blocks > UINT64_MAX / size ||
        info->f_bfree > info->f_blocks || info->f_bavail > info->f_bfree)
        return disk;

    disk.total_bytes = info->f_blocks * size;
    disk.free_bytes = info->f_bfree * size;
    disk.available_bytes = info->f_bavail * size;
    disk.used_bytes = disk.total_bytes - disk.free_bytes;

    /* Reserved free blocks are excluded from ordinary-user capacity. */
    uint64_t capacity = disk.used_bytes + disk.available_bytes;
    if (capacity) {
        disk.valid = true;
        disk.percent = 100.0 * disk.used_bytes / capacity;
    }
    return disk;
}

Disk read_disk(const char *path)
{
    struct statvfs info;
    if (statvfs(path, &info) < 0)
        return (Disk){0};
    return disk_capacity(&info);
}

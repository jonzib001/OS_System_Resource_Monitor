#include "disk.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    struct statvfs fs = {.f_frsize = 1024, .f_bsize = 4096,
                         .f_blocks = 100, .f_bfree = 40, .f_bavail = 15};
    Disk disk = disk_capacity(&fs);
    assert(disk.valid && disk.percent == 80);
    assert(disk.total_bytes == 102400 && disk.free_bytes == 40960);
    assert(disk.used_bytes == 61440 && disk.available_bytes == 15360);
    fs.f_frsize = 0;
    assert(disk_capacity(&fs).total_bytes == 409600);
    fs.f_bavail = 41;
    assert(!disk_capacity(&fs).valid);
    fs.f_bavail = 0;
    fs.f_bfree = 101;
    assert(!disk_capacity(&fs).valid);
    fs.f_bfree = 100;
    assert(!disk_capacity(&fs).valid);
    fs.f_blocks = UINT64_MAX;
    assert(!disk_capacity(&fs).valid);
    fs.f_bsize = 0;
    assert(!disk_capacity(&fs).valid);
    assert(read_disk("/").valid);
    assert(!read_disk("/dev/null/missing").valid);
    puts("PASS: filesystem arithmetic and paths");
}

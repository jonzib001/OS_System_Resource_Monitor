#include "cpu.h"
#include "utils.h"
#include <assert.h>
#include <errno.h>
#include <stdio.h>

int main(void)
{
    char buffer[5];
    assert(read_text("/dev/null", buffer, 1) && !buffer[0]);
    assert(!read_text("/dev/zero", buffer, sizeof buffer) && errno == EOVERFLOW);
    assert(!read_text("/dev/null/missing", buffer, sizeof buffer));
    assert(!read_text(".", buffer, sizeof buffer) && errno == EISDIR);

    CpuSnapshot a = parse_cpu("cpu 400 0 0 600 0 0 0 0 20 0\ncpu0 1");
    CpuSnapshot b = parse_cpu("cpu 480 0 0 610 10 0 0 0 50 0");
    CpuUsage result = cpu_usage(&a, &b);
    assert(result.valid && result.percent == 80.0);
    assert(!cpu_usage(NULL, &b).valid);
    assert(!cpu_usage(&a, &a).valid);
    assert(!cpu_usage(&b, &a).valid);
    b = a;
    b.ticks[IDLE]++;
    result = cpu_usage(&a, &b);
    assert(result.valid && result.percent == 0);
    b = a;
    b.ticks[STEAL]++;
    result = cpu_usage(&a, &b);
    assert(result.valid && result.percent == 100);
    b.ticks[USER] += 100;
    b.ticks[IDLE]--;
    assert(!cpu_usage(&a, &b).valid);
    b.ticks[STEAL] = UINT64_MAX;
    b.ticks[IDLE]++;
    assert(!cpu_usage(&a, &b).valid);
    assert(!parse_cpu("cpu0 1 2 3 4 5 6 7 8").valid);
    assert(!parse_cpu("cpu 1 2\n3 4 5 6 7 8").valid);
    assert(!parse_cpu("cpu 1 2 3 4 5 6 7 8x").valid);
    assert(!parse_cpu("cpu -1 2 3 4 5 6 7 8").valid);
    assert(!parse_cpu("cpu 18446744073709551616 2 3 4 5 6 7 8").valid);
    puts("PASS: bounded reads and CPU");
}

#include "memory.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    Memory m = parse_memory("MemTotal: 1000 kB\nMemAvailable: 400 kB\n"
                            "SwapTotal: 800 kB\nSwapFree: 200 kB\n");
    assert(m.ram.valid && m.ram.total_kib == 1000 && m.ram.available_kib == 400);
    assert(m.ram.used_kib == 600 && m.ram.percent == 60);
    assert(m.swap.valid && m.swap.total_kib == 800 && m.swap.available_kib == 200);
    assert(m.swap.used_kib == 600 && m.swap.percent == 75);

    m = parse_memory("SwapFree: 0 kB\nMemFree: 2 kB\nMemTotal: 10 kB\nSwapTotal: 0 kB");
    assert(!m.ram.valid && m.swap.valid && m.swap.total_kib == 0);
    m = parse_memory("MemAvailable:\t1 kB\nOther: 0\nMemTotal: 2 kB");
    assert(m.ram.valid && m.ram.percent == 50 && !m.swap.valid);
    assert(!parse_memory("MemTotal: 0 kB\nMemAvailable: 0 kB").ram.valid);
    assert(!parse_memory("MemTotal: 2 kB\nMemAvailable: 3 kB").ram.valid);
    assert(!parse_memory("MemTotal: 2 MB\nMemAvailable: 0 kB").ram.valid);
    assert(!parse_memory("SwapTotal: 0 kB\nSwapFree: 1 kB").swap.valid);
    assert(!parse_memory("SwapTotal: 1 kB\nSwapFree: -1 kB").swap.valid);
    assert(!parse_memory("SwapTotal: 1 kB\nSwapFree: 0 kB!").swap.valid);
    assert(!parse_memory("MemTotal: 1 kB\nMemTotal: 1 kB\nMemAvailable: 0 kB").ram.valid);
    puts("PASS: RAM and swap");
}

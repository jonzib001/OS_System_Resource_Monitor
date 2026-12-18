#include "process.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* Fields 4..13, 14..15, 16..21, 22..23 */
#define PREFIX "42 (worker ) (a)) S 1 2 3 4 -1 6 7 8 9 10 "
#define SUFFIX " 16 17 18 -3 20 21 12345 23 "
#define SAMPLE PREFIX "80 20" SUFFIX

static void test_parser(void)
{
    Process row;
    assert(parse_process(SAMPLE "12 25\n", 4096, &row));
    assert(row.pid == 42 && !strcmp(row.name, "worker ) (a)") && row.state == 'S');
    assert(row.user_ticks == 80 && row.system_ticks == 20 && row.start_ticks == 12345);
    assert(row.rss_valid && row.rss_bytes == 49152);
    assert(parse_process("1 (a\nb\033) X 1 2 3 4 5 6 7 8 9 10 80 20" SUFFIX "1", 8192, &row));
    assert(!strcmp(row.name, "a?b?") && row.state == 'X' && row.rss_bytes == 8192);
    assert(parse_process(SAMPLE "-1", 4096, &row) && !row.rss_valid);
    assert(parse_process(SAMPLE "1", -1, &row) && !row.rss_valid);
    assert(parse_process(SAMPLE "18446744073709551615", 4096, &row) && !row.rss_valid);
    assert(!parse_process("0 (bad) S", 4096, &row));
    assert(!parse_process("1 (no closing", 4096, &row));
    assert(!parse_process(SAMPLE, 4096, &row));
    assert(!parse_process(PREFIX "-2 4" SUFFIX "12", 4096, &row));
    assert(!parse_process(PREFIX "2x 4" SUFFIX "12", 4096, &row));
    assert(!parse_process(SAMPLE "12x", 4096, &row));
}

static void test_rates(void)
{
    Process old;
    assert(parse_process(SAMPLE "12", 4096, &old));
    old.time_valid = true;
    old.sampled = (struct timespec){10, 750000000};
    Process now = old;
    now.sampled = (struct timespec){11, 250000000};
    now.user_ticks += 75;
    now.system_ticks += 25;
    ProcessSnapshot a = {&old, 1, true}, b = {&now, 1, true};
    measure_processes(&b, NULL, 100, 192);
    assert(!now.cpu_valid && now.ram_valid && now.ram_percent == 25);
    measure_processes(&b, &a, 100, 192);
    assert(now.cpu_valid && now.cpu_percent == 200);
    measure_processes(&b, &a, 0, 0);
    assert(!now.cpu_valid && !now.ram_valid);
    now.pid++;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
    now.pid--;
    now.start_ticks++;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
    now.start_ticks--;
    now.system_ticks = old.system_ticks - 1;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
    now = old;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
    now.sampled.tv_sec--;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
    now.sampled.tv_sec += 2;
    measure_processes(&b, &a, 100, 192);
    assert(now.cpu_valid && now.cpu_percent == 0);
    old.time_valid = false;
    measure_processes(&b, &a, 100, 192);
    assert(!now.cpu_valid);
}

static void test_ranking(void)
{
    Process rows[] = {
        {.pid=1},
        {.pid=2, .cpu_valid=true, .cpu_percent=15},
        {.pid=3, .cpu_valid=true, .cpu_percent=15, .rss_valid=true, .rss_bytes=80},
        {.pid=4, .cpu_valid=true, .rss_valid=true, .rss_bytes=80},
        {.pid=5, .cpu_valid=true, .cpu_percent=2},
        {.pid=6, .cpu_valid=true, .cpu_percent=30},
        {.pid=7, .rss_valid=true, .rss_bytes=200}
    };
    ProcessSnapshot snap = {rows, 0, true};
    const Process *cpu[7], *ram[7];
    assert(!top_processes(&snap, BY_CPU, cpu, 5));
    snap.count = 4;
    assert(top_processes(&snap, BY_CPU, cpu, 5) == 4);
    assert(cpu[0]->pid == 2 && cpu[1]->pid == 3 && cpu[2]->pid == 4 && cpu[3]->pid == 1);
    snap.count = 7;
    assert(top_processes(&snap, BY_CPU, cpu, 1) == 1 && cpu[0]->pid == 6);
    assert(top_processes(&snap, BY_RSS, ram, 7) == 7);
    assert(top_processes(&snap, BY_CPU, cpu, 5) == 5);
    assert(top_processes(&snap, BY_RSS, ram, 5) == 5);
    assert(cpu[0]->pid == 6 && cpu[4]->pid == 4);
    assert(ram[0]->pid == 7 && ram[1]->pid == 3 && ram[2]->pid == 4);
    assert(!ram[3]->rss_valid && ram[3]->pid == 1 && rows[0].pid == 1);
}

static bool contains(ProcessSnapshot snapshot, int pid)
{
    for (size_t i = 0; i < snapshot.count; ++i)
        if (snapshot.rows[i].pid == pid)
            return true;
    return false;
}

static void test_exit(void)
{
    /* Only the test child waits on this pipe. Closing it allows a normal exit. */
    int channel[2];
    assert(pipe(channel) == 0);
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0) {
        char byte;
        close(channel[1]);
        _exit(read(channel[0], &byte, 1) == 0 ? 0 : 1);
    }
    assert(close(channel[0]) == 0);
    ProcessSnapshot a = scan_processes();
    assert(close(channel[1]) == 0);
    int status;
    assert(waitpid(child, &status, 0) == child && WIFEXITED(status) && !WEXITSTATUS(status));
    ProcessSnapshot b = scan_processes();
    assert(a.valid && b.valid && contains(a, child) && !contains(b, child));
    assert(contains(b, getpid()));
    measure_processes(&b, &a, sysconf(_SC_CLK_TCK), 0);
    assert(!contains(b, child));
    free_snapshot(&a);
    free_snapshot(&b);
    assert(!a.rows && !b.rows && !a.count && !b.count);
}

int main(void)
{
    test_parser();
    test_rates();
    test_ranking();
    test_exit();
    puts("PASS: process parsing, rates, rankings and live child exit");
}

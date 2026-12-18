#include "alerts.h"
#include "cpu.h"
#include "disk.h"
#include "memory.h"
#include "process.h"
#include "system_info.h"
#include <errno.h>
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>

#include <unistd.h>

static bool wait_interval(unsigned interval)
{
    struct timespec delay = {.tv_sec = interval};
    while (nanosleep(&delay, &delay) < 0) {
        if (errno != EINTR) {
            perror("nanosleep");
            return false;
        }
    }
    return true;
}

static void print_top(const Process **top, size_t count, ProcessOrder order)
{
    printf("\nTop %zu by %s\n", count, order == BY_CPU ? "CPU" : "resident memory");
    puts("     PID  NAME                 STATE      CPU%    RSS MiB     RAM%");
    for (size_t i = 0; i < count; ++i) {
        const Process *p = top[i];
        printf("%8d  %-20.20s   %c ", p->pid, p->name, p->state);
        if (p->cpu_valid)
            printf("%10.1f", p->cpu_percent);
        else
            printf("%10s", "N/A");
        if (p->rss_valid)
            printf("%11.2f", p->rss_bytes / 1048576.0);
        else
            printf("%11s", "N/A");
        if (p->ram_valid)
            printf("%9.2f\n", p->ram_percent);
        else
            printf("%9s\n", "N/A");
    }
}

static void print_memory(const char *label, Capacity value, const char *remaining)
{
    printf("%-20s", label);
    if (!value.valid)
        puts("N/A");
    else if (!value.total_kib)
        puts("Disabled / N/A");
    else
        printf("%.1f%%  %.1f / %.1f MiB used, %.1f MiB %s\n",
               value.percent, value.used_kib / 1024.0, value.total_kib / 1024.0,
               value.available_kib / 1024.0, remaining);
}

static void report_alerts(const Config *cfg, AlertState states[], const Reading samples[])
{
    printf("\nAlerts (persistence: %u consecutive samples)\n", cfg->persistence);
    for (int r = 0; r < RESOURCE_COUNT; ++r) {
        AlertState *state = &states[r];
        Severity old = state->level;
        Reading sample = samples[r];
        bool changed = update_alert(state, sample, cfg->limits[r], cfg->persistence);
        printf("  %-5s ", resource_name[r]);
        if (!state->verified && state->level == NORMAL) {
            puts("N/A");
            continue;
        }
        if (changed)
            printf("%s -> ", level_name[old]);
        printf("%s", level_name[state->level]);
        if (!state->verified)
            printf(" (unverified)");
        else if (state->level != NORMAL) {
            const Process *p = sample.leader;
            if (r == CPU || r == RAM) {
                if (p && (r == CPU ? p->cpu_valid : p->ram_valid))
                    printf("  Possible contributor: %s (PID %d, %.2f%%)", p->name, p->pid,
                           r == CPU ? p->cpu_percent : p->ram_percent);
                else
                    printf("  Possible contributor unavailable");
            }
        } else if (state->warning_run)
            printf(" (high %u/%u)", state->warning_run, cfg->persistence);
        putchar('\n');
        if (changed && !log_event(cfg, r, old, state->level, sample))
            fprintf(stderr, "Log error for %s (%s): %s\n",
                    resource_name[r], cfg->log_path, strerror(errno));
    }
}

static bool display_sample(const Config *cfg, AlertState states[], CpuUsage cpu,
                           Memory memory, const ProcessSnapshot *current)
{
    const Process *by_cpu[MAX_TOP], *by_ram[MAX_TOP];
    size_t ncpu = top_processes(current, BY_CPU, by_cpu, cfg->top_count);
    size_t nram = top_processes(current, BY_RSS, by_ram, cfg->top_count);
    Disk root = read_disk(cfg->filesystem);
    uint64_t seconds;
    char uptime[40];
    bool have_uptime = read_uptime(&seconds) &&
                       format_uptime(seconds, uptime, sizeof uptime);

    puts("System Resource Monitor");
    if (cpu.valid)
        printf("CPU (%u s interval)  %.1f%%\n", cfg->interval, cpu.percent);
    else
        puts("CPU                 N/A");
    print_memory("RAM", memory.ram, "available");
    print_memory("Swap", memory.swap, "free");
    if (root.valid) {
        const double gib = 1073741824.0;
        printf("Filesystem %s        %.2f%%  %.3f / %.3f GiB used, %.3f GiB available\n",
               cfg->filesystem, root.percent, root.used_bytes / gib, root.total_bytes / gib,
               root.available_bytes / gib);
    } else {
        printf("Filesystem %s        N/A\n", cfg->filesystem);
    }
    printf("Uptime              %s\n", have_uptime ? uptime : "N/A");
    if (current->valid) {
        printf("Visible PIDs        %zu (readable records)\n", current->count);
        if (current->count) {
            puts("Process CPU: 100% = one logical CPU");
            print_top(by_cpu, ncpu, BY_CPU);
            print_top(by_ram, nram, BY_RSS);
        }
    } else {
        puts("Visible PIDs        N/A (scan failed)");
    }

    Reading samples[RESOURCE_COUNT] = {
        [CPU] = {.valid=cpu.valid, .percent=cpu.percent, .leader=ncpu ? by_cpu[0] : NULL},
        [RAM] = {.valid=memory.ram.valid, .percent=memory.ram.percent,
                 .leader=nram ? by_ram[0] : NULL},
        [DISK] = {.valid=root.valid, .percent=root.percent,
                  .used=root.used_bytes, .other=root.available_bytes},
        [SWAP] = {.valid=memory.swap.valid && memory.swap.total_kib != 0,
                  .percent=memory.swap.percent, .used=memory.swap.used_kib,
                  .other=memory.swap.total_kib}
    };
    report_alerts(cfg, states, samples);
    if (fflush(stdout) == EOF || ferror(stdout)) {
        perror("resource_monitor: standard output");
        return false;
    }
    return true;
}

int main(int argc, char **argv)
{
    Config cfg;
    char error[1024];
    ConfigResult result = load_config(argc, argv, &cfg, error, sizeof error);
    if (result == CONFIG_HELP) {
        print_help();
        return EXIT_SUCCESS;
    }
    if (result == CONFIG_ERROR) {
        fprintf(stderr, "Configuration error: %s\n", error);
        return EXIT_FAILURE;
    }

    AlertState states[RESOURCE_COUNT] = {0};
    ProcessSnapshot previous = scan_processes();
    CpuSnapshot first = read_cpu();
    long ticks = sysconf(_SC_CLK_TCK);
    int status = EXIT_SUCCESS;
    for (unsigned i = 1; i <= cfg.samples; ++i) {
        if (!wait_interval(cfg.interval)) {
            status = EXIT_FAILURE;
            break;
        }
        CpuSnapshot second = read_cpu();
        ProcessSnapshot current = scan_processes();
        Memory memory = read_memory();
        measure_processes(&current, &previous, ticks,
                          memory.ram.valid ? memory.ram.total_kib : 0);
        free_snapshot(&previous);
        previous = current;
        printf("\nSample %u/%u\n", i, cfg.samples);
        if (!display_sample(&cfg, states, cpu_usage(&first, &second), memory, &current)) {
            status = EXIT_FAILURE;
            break;
        }
        first = second;
    }
    free_snapshot(&previous);
    return status;
}

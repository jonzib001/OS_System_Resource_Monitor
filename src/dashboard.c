#include "dashboard.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

Display display_mode(const Config *cfg)
{
    const char *term = getenv("TERM");
    bool live = !cfg->plain && isatty(STDOUT_FILENO) && term && *term &&
                strcmp(term, "dumb") && strcmp(term, "unknown");
    return (Display){live, live && !cfg->no_color && !getenv("NO_COLOR")};
}

static const char *tint(Display mode, Severity level)
{
    if (!mode.color)
        return "";
    if (level == CRITICAL)
        return "\033[1;31m";
    if (level == WARNING)
        return "\033[1;33m";
    return "\033[1;36m";
}

static void resource_row(Display mode, const Dashboard *view, Resource r)
{
    Reading value = view->readings[r];
    const AlertState *state = &view->alerts[r];
    printf(" %-5s ", resource_name[r]);
    if (!state->verified) {
        if (r == SWAP && view->memory.swap.valid && !view->memory.swap.total_kib)
            puts("Disabled");
        else
            puts("N/A");
        return;
    }

    int filled = (int)(value.percent * 0.2 + 0.5);
    printf("%s[", tint(mode, state->level));
    for (int i = 0; i < 20; ++i)
        putchar(i < filled ? '#' : '-');
    printf("] %6.2f%%%s", value.percent, mode.color ? "\033[0m" : "");
    if (r == CPU) {
        printf("   All logical CPUs");
    } else if (r == DISK) {
        const double gib = 1073741824.0;
        printf("   %.2f GiB used, %.2f GiB avail", view->disk.used_bytes / gib,
               view->disk.available_bytes / gib);
    } else {
        Capacity c = r == RAM ? view->memory.ram : view->memory.swap;
        printf("   %.1f / %.1f MiB used", c.used_kib / 1024.0, c.total_kib / 1024.0);
    }
    putchar('\n');
}

static void process_table(const Config *cfg, const Dashboard *view)
{
    printf("\n TOP %zu BY %s    |    100%% CPU = one logical CPU\n",
           view->count, cfg->sort_memory ? "MEMORY" : "CPU");
    if (!view->scan_valid || !view->count) {
        puts(view->scan_valid ? " No readable processes" : " Process scan unavailable");
        return;
    }
    puts("      PID  NAME                 STATE      CPU%    RSS MiB     RAM%");
    for (size_t i = 0; i < view->count; ++i) {
        const Process *p = view->rows[i];
        printf(" %8d  %-20.20s   %c ", p->pid, p->name, p->state);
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

static void alert_panel(Display mode, const Config *cfg, const Dashboard *view)
{
    printf("\n ALERTS    |    %u consecutive samples\n", cfg->persistence);
    bool shown = false;
    for (int r = 0; r < RESOURCE_COUNT; ++r) {
        const AlertState *s = &view->alerts[r];
        if (s->level == NORMAL && view->before[r] == NORMAL && !s->warning_run)
            continue;
        shown = true;
        printf(" %-5s %s", resource_name[r], tint(mode, s->level));
        if (view->before[r] != s->level)
            printf("%s -> ", level_name[view->before[r]]);
        printf("%s%s", level_name[s->level], mode.color ? "\033[0m" : "");
        if (!s->verified)
            printf(" (unverified)");
        else if (s->level == NORMAL && s->warning_run)
            printf("  High %u/%u", s->warning_run, cfg->persistence);
        else if (s->level != NORMAL && (r == CPU || r == RAM)) {
            const Process *p = view->readings[r].leader;
            if (p && (r == CPU ? p->cpu_valid : p->ram_valid))
                printf("  Top: %.16s (%d) %.2f%%", p->name, p->pid,
                       r == CPU ? p->cpu_percent : p->ram_percent);
            else
                printf("  Top process unavailable");
        }
        putchar('\n');
    }
    if (!shown)
        puts(" No active alerts");
    if (view->log_error)
        printf(" LOG ERROR: %.60s\n", strerror(view->log_error));
    printf(" Log: %.47s  |  Saved: %lu\n", cfg->log_path, view->logged);
}

bool render_dashboard(Display mode, const Config *cfg, const Dashboard *view)
{
    if (mode.live)
        fputs("\033[H\033[2J", stdout);
    printf("%s SYSTEM RESOURCE MONITOR%s    |    CS311    |    Sample %" PRIu64,
           tint(mode, NORMAL), mode.color ? "\033[0m" : "", view->number);
    if (cfg->samples)
        printf("/%u", cfg->samples);
    printf("\n Refresh: %us   Uptime: %s   Visible PIDs: ", cfg->interval, view->uptime);
    if (view->scan_valid)
        printf("%zu (readable)\n", view->visible);
    else
        puts("N/A");
    printf(" Filesystem: %.56s\n\n", cfg->filesystem);
    for (int r = 0; r < RESOURCE_COUNT; ++r)
        resource_row(mode, view, r);
    process_table(cfg, view);
    alert_panel(mode, cfg, view);
    if (mode.live && !cfg->samples)
        puts(" Ctrl+C to exit");
    else
        putchar('\n');
    return fflush(stdout) == 0 && !ferror(stdout);
}

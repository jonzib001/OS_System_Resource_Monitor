#include "cpu.h"
#include "dashboard.h"
#include "system_info.h"
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>

static volatile sig_atomic_t stopping;

static void request_stop(int signal_number)
{
    (void)signal_number;
    stopping = 1;
}

static bool install_handlers(void)
{
    /* Restart interrupted terminal writes. pselect still wakes on a signal. */
    struct sigaction action = {.sa_handler = request_stop, .sa_flags = SA_RESTART};
    return sigemptyset(&action.sa_mask) == 0 &&
           sigaction(SIGINT, &action, NULL) == 0 &&
           sigaction(SIGTERM, &action, NULL) == 0;
}

static bool wait_interval(unsigned seconds)
{
    /* Block stop signals between checking the flag and entering the wait.
       pselect atomically restores the old mask while the process sleeps. */
    sigset_t blocked, original;
    if (sigemptyset(&blocked) || sigaddset(&blocked, SIGINT) ||
        sigaddset(&blocked, SIGTERM) || sigprocmask(SIG_BLOCK, &blocked, &original))
        return false;

    struct timespec delay = {.tv_sec = seconds};
    int result = stopping ? 0 : pselect(0, NULL, NULL, NULL, &delay, &original);
    int error = errno;
    if (sigprocmask(SIG_SETMASK, &original, NULL))
        return false;
    if (result < 0 && !(error == EINTR && stopping)) {
        errno = error;
        return false;
    }
    return true;
}

static void collect_sample(Dashboard *view, const Config *cfg, CpuUsage cpu,
                           const ProcessSnapshot *current)
{
    view->scan_valid = current->valid;
    view->visible = current->count;
    ProcessOrder order = cfg->sort_memory ? BY_RSS : BY_CPU;
    view->count = top_processes(current, order, view->rows, cfg->top_count);
    /* The other ranking only needs its leader for alerts. */
    const Process *other = NULL;
    top_processes(current, cfg->sort_memory ? BY_CPU : BY_RSS, &other, 1);
    const Process *first = view->count ? view->rows[0] : NULL;

    uint64_t seconds;
    if (!read_uptime(&seconds) || !format_uptime(seconds, view->uptime, sizeof view->uptime))
        strcpy(view->uptime, "N/A");
    view->disk = read_disk(cfg->filesystem);
    Capacity ram = view->memory.ram, swap = view->memory.swap;
    view->readings[CPU] = (Reading){.valid=cpu.valid, .percent=cpu.percent,
                                   .leader=cfg->sort_memory ? other : first};
    view->readings[RAM] = (Reading){.valid=ram.valid, .percent=ram.percent,
                                   .leader=cfg->sort_memory ? first : other};
    view->readings[DISK] = (Reading){.valid=view->disk.valid, .percent=view->disk.percent,
                                    .used=view->disk.used_bytes, .other=view->disk.available_bytes};
    view->readings[SWAP] = (Reading){.valid=swap.valid && swap.total_kib != 0,
                                    .percent=swap.percent, .used=swap.used_kib,
                                    .other=swap.total_kib};
}

static void evaluate_alerts(Dashboard *view, const Config *cfg)
{
    for (int r = 0; r < RESOURCE_COUNT; ++r) {
        AlertState *state = &view->alerts[r];
        view->before[r] = state->level;
        if (!update_alert(state, view->readings[r], cfg->limits[r], cfg->persistence))
            continue;
        if (log_event(cfg, r, view->before[r], state->level, view->readings[r])) {
            ++view->logged;
        } else {
            /* Keep evidence of missed events visible across redraws. */
            view->log_error = errno;
            fprintf(stderr, "Log error for %s (%s): %s\n",
                    resource_name[r], cfg->log_path, strerror(view->log_error));
        }
    }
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
    if (!install_handlers()) {
        perror("signal setup");
        return EXIT_FAILURE;
    }

    Display mode = display_mode(&cfg);
    if (mode.live) {
        /* Flush one frame together instead of issuing a write for each row. */
        static char frame_buffer[16384];
        if (setvbuf(stdout, frame_buffer, _IOFBF, sizeof frame_buffer) != 0) {
            fputs("Cannot buffer terminal output\n", stderr);
            return EXIT_FAILURE;
        }
        puts("System Resource Monitor | Warming up CPU and process counters...");
        if (fflush(stdout) || ferror(stdout))
            return EXIT_FAILURE;
    }
    Dashboard view = {0};
    ProcessSnapshot previous = scan_processes();
    CpuSnapshot first = read_cpu();
    long ticks = sysconf(_SC_CLK_TCK);
    int status = EXIT_SUCCESS;
    while (!stopping && (!cfg.samples || view.number < cfg.samples)) {
        if (!wait_interval(cfg.interval)) {
            perror("wait for sample");
            status = EXIT_FAILURE;
            break;
        }
        if (stopping)
            break;

        CpuSnapshot second = read_cpu();
        ProcessSnapshot current = scan_processes();
        view.memory = read_memory();
        measure_processes(&current, &previous, ticks,
                          view.memory.ram.valid ? view.memory.ram.total_kib : 0);
        free_snapshot(&previous);
        previous = current;
        ++view.number;
        collect_sample(&view, &cfg, cpu_usage(&first, &second), &previous);
        first = second;
        evaluate_alerts(&view, &cfg);
        if (!render_dashboard(mode, &cfg, &view)) {
            perror("resource_monitor: standard output");
            status = EXIT_FAILURE;
            break;
        }
    }
    free_snapshot(&previous);
    /* The renderer never hides the cursor or changes terminal input modes. */
    if (mode.live && stopping && status == EXIT_SUCCESS) {
        if (puts("\nMonitor stopped.") == EOF || fflush(stdout))
            status = EXIT_FAILURE;
    }
    return status;
}

#include "alerts.h"
#include <assert.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* Inject an interruption and force short writes only in this test executable. */
static int writes;
ssize_t __real_write(int fd, const void *buf, size_t n);
ssize_t __wrap_write(int fd, const void *buf, size_t n)
{
    if (++writes == 1) {
        errno = EINTR;
        return -1;
    }
    return __real_write(fd, buf, n > 13 ? 13 : n);
}

static bool step(AlertState *state, double usage)
{
    Reading sample = {.valid = true, .percent = usage};
    return update_alert(state, sample, (Limits){80,95}, 5);
}

static void quiet(AlertState *state, double usage, int samples)
{
    for (int i = 0; i < samples; ++i)
        assert(!step(state, usage));
}

static void transitions(void)
{
    AlertState s = {0};
    quiet(&s, 79.9, 100);
    quiet(&s, 80, 4);
    assert(s.level == NORMAL && step(&s, 80) && s.level == WARNING);
    quiet(&s, 87, 10);
    assert(s.warning_run == 5 && step(&s, 79) && s.level == NORMAL);
    assert(!s.warning_run && !s.critical_run);
    quiet(&s, 95, 4);
    assert(step(&s, 95) && s.level == CRITICAL);
    quiet(&s, 99, 10);
    assert(s.critical_run == 5 && step(&s, 85) && s.level == WARNING);
    quiet(&s, 95, 4);
    assert(step(&s, 95) && s.level == CRITICAL);
    assert(!step(&s, NAN) && !s.verified && s.level == CRITICAL);
    assert(!step(&s, 95) && s.verified && s.level == CRITICAL);
    assert(step(&s, 79) && s.level == NORMAL);

    quiet(&s, 98, 1);
    quiet(&s, 70, 1);
    quiet(&s, 85, 4);
    assert(!update_alert(&s, (Reading){0}, (Limits){80,95}, 5));
    quiet(&s, 85, 4);
    assert(step(&s, 85) && s.level == WARNING);
    assert(!update_alert(&s, (Reading){0}, (Limits){80,95}, 5));
    assert(!s.verified && s.level == WARNING);
    assert(!step(&s, 85) && s.verified && s.level == WARNING);
    assert(step(&s, 0) && s.level == NORMAL);
    assert(!step(&s, 101) && !s.verified);
}

static void check_line(FILE *file, const char *transition, const char *context)
{
    char line[1280];
    assert(fgets(line, sizeof line, file));
    int y,m,d,h,min,s,zone;
    assert(sscanf(line, "%4d-%2d-%2dT%2d:%2d:%2d%d", &y,&m,&d,&h,&min,&s,&zone) == 7);
    assert(y >= 1970 && m >= 1 && m <= 12 && d >= 1 && d <= 31);
    assert(strstr(line, transition) && strstr(line, context) && strchr(line, '\n'));
    assert(strstr(line, "warning=80% | critical=95% | persistence=5"));
}

static void logging(void)
{
    char dir[] = "/tmp/monitor-log-XXXXXX";
    assert(mkdtemp(dir));
    Config cfg = {.persistence=5, .filesystem="/"};
    snprintf(cfg.log_path, sizeof cfg.log_path, "%s/events", dir);
    Process p = {.pid=17, .name="safe\n|name", .cpu_valid=true, .cpu_percent=125};
    Reading samples[] = {
        [CPU]={.valid=true, .percent=85, .leader=&p},
        [RAM]={.valid=true, .percent=96},
        [DISK]={.valid=true, .percent=90, .used=900, .other=100},
        [SWAP]={.valid=false, .percent=100}
    };
    AlertState states[RESOURCE_COUNT] = {0};
    unsigned events = 0;
    for (int i = 0; i < 15; ++i) {
        for (int r = 0; r < RESOURCE_COUNT; ++r) {
            cfg.limits[r] = (Limits){80,95};
            Severity old = states[r].level;
            if (update_alert(&states[r], samples[r], cfg.limits[r], cfg.persistence)) {
                assert(i == 4 && log_event(&cfg, r, old, states[r].level, samples[r]));
                ++events;
            }
        }
    }
    assert(events == 3 && writes > 4 && states[SWAP].level == NORMAL);
    assert(states[CPU].level == WARNING && states[RAM].level == CRITICAL);
    samples[RAM].leader = &p;
    p.ram_valid = true;
    p.ram_percent = 12.5;
    samples[RAM].percent = 79;
    assert(step(&states[RAM], 79) && states[CPU].level == WARNING);
    assert(log_event(&cfg, RAM, CRITICAL, NORMAL, samples[RAM]));
    samples[SWAP] = (Reading){.valid=true, .percent=90, .used=9, .other=10};
    assert(log_event(&cfg, SWAP, NORMAL, WARNING, samples[SWAP]));
    FILE *file = fopen(cfg.log_path, "r");
    assert(file);
    check_line(file, "CPU | NORMAL->WARNING | usage=85.00%", "top_pid=17 top_name=\"safe??name\" top_cpu=125.00%");
    check_line(file, "RAM | NORMAL->CRITICAL", "top=unavailable");
    check_line(file, "DISK | NORMAL->WARNING", "path=/ used_bytes=900 available_bytes=100");
    check_line(file, "RAM | CRITICAL->NORMAL", "top_ram=12.50%");
    check_line(file, "SWAP | NORMAL->WARNING", "used_KiB=9 total_KiB=10");
    assert(fgetc(file) == EOF && !ferror(file) && !fclose(file));
    struct stat info;
    assert(!stat(cfg.log_path, &info) && !(info.st_mode & 077));
    assert(!unlink(cfg.log_path));
    strcpy(cfg.log_path, dir);
    assert(!log_event(&cfg, CPU, NORMAL, WARNING, samples[CPU]));
    assert(states[CPU].level == WARNING && step(&states[CPU], 20));
    assert(!rmdir(dir));
}

int main(void)
{
    transitions();
    logging();
    puts("PASS: persistence, transitions, independent alerts and append logging");
}

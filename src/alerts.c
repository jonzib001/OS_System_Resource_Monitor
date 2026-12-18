#include "alerts.h"
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

const char *const resource_name[] = {"CPU", "RAM", "DISK", "SWAP"};
const char *const level_name[] = {"NORMAL", "WARNING", "CRITICAL"};

static void count_sample(unsigned *count, bool high, unsigned limit)
{
    if (!high)
        *count = 0;
    else if (*count < limit)
        ++*count;
}

bool update_alert(AlertState *state, Reading sample, Limits limits, unsigned persistence)
{
    double usage = sample.percent;
    state->verified = sample.valid && isfinite(usage) && usage >= 0 && usage <= 100;
    if (!state->verified) {
        /* Missing data breaks a streak but cannot prove recovery. */
        state->warning_run = state->critical_run = 0;
        return false;
    }
    count_sample(&state->warning_run, usage >= limits.warning, persistence);
    count_sample(&state->critical_run, usage >= limits.critical, persistence);

    Severity previous = state->level;
    if (usage < limits.warning)
        state->level = NORMAL;
    else if (state->critical_run == persistence)
        state->level = CRITICAL;
    else if (previous == CRITICAL)
        state->level = usage >= limits.critical ? CRITICAL : WARNING;
    else if (state->warning_run == persistence)
        state->level = WARNING;
    return previous != state->level;
}

static int context(char *text, size_t size, const Config *cfg, Resource r, Reading sample)
{
    if (r == DISK)
        return snprintf(text, size, "path=%s used_bytes=%" PRIu64 " available_bytes=%" PRIu64,
                        cfg->filesystem, sample.used, sample.other);
    if (r == SWAP)
        return snprintf(text, size, "used_KiB=%" PRIu64 " total_KiB=%" PRIu64,
                        sample.used, sample.other);

    const Process *p = sample.leader;
    if (!p || !(r == CPU ? p->cpu_valid : p->ram_valid))
        return snprintf(text, size, "top=unavailable");

    char name[sizeof p->name] = {0};
    for (size_t i = 0; i < sizeof name - 1 && p->name[i]; ++i) {
        unsigned char c = p->name[i];
        name[i] = isprint(c) && c != '|' && c != '"' && c != '\\' ? (char)c : '?';
    }
    return snprintf(text, size, "top_pid=%d top_name=\"%s\" top_%s=%.2f%%",
                    p->pid, name, r == CPU ? "cpu" : "ram",
                    r == CPU ? p->cpu_percent : p->ram_percent);
}

static bool append_record(const char *path, const char *record, size_t length)
{
    int fd;
    do {
        fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_NONBLOCK | O_NOFOLLOW, 0600);
    } while (fd < 0 && errno == EINTR);
    if (fd < 0)
        return false;

    struct stat info;
    int error = 0;
    if (fstat(fd, &info) < 0)
        error = errno;
    else if (!S_ISREG(info.st_mode))
        error = EINVAL;

    while (!error && length) {
        ssize_t n = write(fd, record, length);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            error = n < 0 ? errno : EIO;
            break;
        }
        record += n;
        length -= (size_t)n;
    }
    if (close(fd) < 0 && !error)
        return false;
    if (error)
        errno = error;
    return !error;
}

bool log_event(const Config *cfg, Resource resource, Severity from, Severity to,
               Reading sample)
{
    time_t now = time(NULL);
    struct tm local;
    char stamp[48], details[768], line[1280];
    if (now == (time_t)-1 || !localtime_r(&now, &local) ||
        !strftime(stamp, sizeof stamp, "%Y-%m-%dT%H:%M:%S%z", &local)) {
        errno = EOVERFLOW;
        return false;
    }
    int n = context(details, sizeof details, cfg, resource, sample);
    if (n < 0 || (size_t)n >= sizeof details) {
        errno = EOVERFLOW;
        return false;
    }
    Limits limits = cfg->limits[resource];
    n = snprintf(line, sizeof line,
                 "%s | %s | %s->%s | usage=%.2f%% | warning=%.10g%% | critical=%.10g%%"
                 " | persistence=%u | %s\n",
                 stamp, resource_name[resource], level_name[from], level_name[to],
                 sample.percent, limits.warning, limits.critical, cfg->persistence, details);
    if (n < 0 || (size_t)n >= sizeof line) {
        errno = EOVERFLOW;
        return false;
    }
    return append_record(cfg->log_path, line, (size_t)n);
}

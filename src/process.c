#include "process.h"
#include "utils.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static bool parse_pid(const char **p, int *pid)
{
    uint64_t value;
    if (!isdigit((unsigned char)**p) || !parse_uint(p, &value) ||
        value == 0 || value > INT_MAX)
        return false;
    *pid = (int)value;
    return true;
}

bool parse_process(const char *text, long page_size, Process *out)
{
    Process row = {0};
    if (!parse_pid(&text, &row.pid) || strncmp(text, " (", 2) != 0)
        return false;
    const char *name = text + 2;
    /* comm may itself contain spaces, newlines and closing parentheses. */
    const char *end = strrchr(name, ')');
    if (!end || end[1] != ' ' || !isgraph((unsigned char)end[2]) || end[3] != ' ')
        return false;
    row.state = end[2];
    size_t length = (size_t)(end - name);
    if (length >= sizeof row.name)
        length = sizeof row.name - 1;
    for (size_t i = 0; i < length; ++i)
        row.name[i] = isprint((unsigned char)name[i]) ? name[i] : '?';

    const char *p = end + 4;
    for (int field = 4; field <= 24; ++field) {
        p += strspn(p, " \t");
        bool negative = *p == '-';
        if (negative)
            ++p;
        uint64_t value;
        if (!isdigit((unsigned char)*p) || !parse_uint(&p, &value))
            return false;
        if (field < 24 && *p != ' ' && *p != '\t')
            return false;
        if (negative && (field == 14 || field == 15 || field == 22))
            return false;
        switch (field) {
        case 14: row.user_ticks = value; break;
        case 15: row.system_ticks = value; break;
        case 22: row.start_ticks = value; break;
        case 24:
            if (*p && !isspace((unsigned char)*p))
                return false;
            if (!negative && page_size > 0 && value <= UINT64_MAX / page_size) {
                row.rss_bytes = value * page_size;
                row.rss_valid = true;
            }
            break;
        }
    }
    *out = row;
    return true;
}

static int compare_pid(const void *left, const void *right)
{
    const Process *a = left, *b = right;
    return (a->pid > b->pid) - (a->pid < b->pid);
}

static bool read_process(int pid, long page_size, Process *row)
{
    char path[64], text[4096];
    int n = snprintf(path, sizeof path, "/proc/%d/stat", pid);
    if (n < 0 || (size_t)n >= sizeof path || !read_text(path, text, sizeof text))
        return false;
    struct timespec now;
    bool timed = clock_gettime(CLOCK_MONOTONIC, &now) == 0;
    if (!parse_process(text, page_size, row) || row->pid != pid)
        return false;
    if (timed) {
        row->sampled = now;
        row->time_valid = true;
    }
    return true;
}

void free_snapshot(ProcessSnapshot *snapshot)
{
    free(snapshot->rows);
    *snapshot = (ProcessSnapshot){0};
}

ProcessSnapshot scan_processes(void)
{
    ProcessSnapshot result = {0};
    DIR *dir = opendir("/proc");
    if (!dir)
        return result;

    long page_size = sysconf(_SC_PAGESIZE);
    size_t capacity = 0;
    for (;;) {
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (!entry) {
            result.valid = errno == 0;
            break;
        }
        const char *p = entry->d_name;
        int pid;
        if (!parse_pid(&p, &pid) || *p)
            continue;

        /* A process may exit or become inaccessible after readdir. */
        Process row;
        if (!read_process(pid, page_size, &row))
            continue;
        if (result.count == capacity) {
            if (capacity >= 1048576)
                break;
            size_t next = capacity ? capacity * 2 : 64;
            Process *rows = realloc(result.rows, next * sizeof *rows);
            if (!rows)
                break;
            result.rows = rows;
            capacity = next;
        }
        result.rows[result.count++] = row;
    }
    if (closedir(dir) < 0 || !result.valid)
        free_snapshot(&result);
    else if (result.count > 1)
        qsort(result.rows, result.count, sizeof *result.rows, compare_pid);
    return result;
}

void measure_processes(ProcessSnapshot *current, const ProcessSnapshot *previous,
                       long ticks_per_second, uint64_t total_kib)
{
    for (size_t i = 0; i < current->count; ++i) {
        Process *row = &current->rows[i];
        row->ram_valid = row->rss_valid && total_kib > 0;
        if (row->ram_valid)
            row->ram_percent = 100.0 * row->rss_bytes / (1024.0 * total_kib);

        row->cpu_valid = false;
        if (!previous || !previous->valid || !previous->count ||
            !row->time_valid || ticks_per_second <= 0)
            continue;
        const Process *old = bsearch(row, previous->rows, previous->count,
                                     sizeof *row, compare_pid);
        /* A recycled PID starts a new baseline even if its counters are higher. */
        if (!old || old->start_ticks != row->start_ticks || !old->time_valid ||
            row->user_ticks < old->user_ticks || row->system_ticks < old->system_ticks)
            continue;
        double elapsed = (double)row->sampled.tv_sec - old->sampled.tv_sec +
                         (row->sampled.tv_nsec - old->sampled.tv_nsec) / 1e9;
        if (elapsed <= 0)
            continue;
        double ticks = (double)(row->user_ticks - old->user_ticks) +
                       (row->system_ticks - old->system_ticks);
        row->cpu_percent = 100.0 * ticks / (ticks_per_second * elapsed);
        row->cpu_valid = true;
    }
}

static bool ranks_before(const Process *a, const Process *b, ProcessOrder order)
{
    bool valid_a = order == BY_CPU ? a->cpu_valid : a->rss_valid;
    bool valid_b = order == BY_CPU ? b->cpu_valid : b->rss_valid;
    if (valid_a != valid_b)
        return valid_a;
    if (valid_a && order == BY_CPU && a->cpu_percent != b->cpu_percent)
        return a->cpu_percent > b->cpu_percent;
    if (valid_a && order == BY_RSS && a->rss_bytes != b->rss_bytes)
        return a->rss_bytes > b->rss_bytes;
    return a->pid < b->pid;
}

size_t top_processes(const ProcessSnapshot *snapshot, ProcessOrder order,
                     const Process **top, size_t limit)
{
    /* Keep the requested leaders without disturbing PID order for bsearch. */
    size_t count = 0;
    for (size_t i = 0; i < snapshot->count; ++i) {
        const Process *row = &snapshot->rows[i];
        size_t pos = 0;
        while (pos < count && !ranks_before(row, top[pos], order))
            ++pos;
        if (pos == limit)
            continue;
        if (count < limit)
            ++count;
        for (size_t j = count - 1; j > pos; --j)
            top[j] = top[j - 1];
        top[pos] = row;
    }
    return count;
}

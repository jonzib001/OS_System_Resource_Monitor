#include "config.h"
#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const Config defaults = {
    .limits = {[CPU]={80,95}, [RAM]={80,95}, [DISK]={85,95}, [SWAP]={50,90}},
    .interval = 1, .persistence = 5, .top_count = 5,
    .filesystem = "/", .log_path = "logs/alerts.log"
};

void print_help(void)
{
    puts("Usage: ./resource_monitor [options]\n"
         "  --config FILE      Load a required configuration file\n"
         "  --interval N       Sleep 1..3600 seconds between updates (default 1)\n"
         "  --sort cpu|memory  Rank by recent CPU (default) or resident memory\n"
         "  --samples N        Stop after 1..100000 updates (default: until Ctrl+C)\n"
         "  --plain            Print sequential samples without terminal controls\n"
         "  --no-color         Keep live refresh without colored text\n"
         "  --help             Show this help and exit\n"
         "Defaults: top 5, 5 consecutive samples. Process CPU: 100% = one logical CPU.\n"
         "Warning/critical (%): CPU 80/95, RAM 80/95, disk 85/95, swap 50/90.\n"
         "Filesystem /, log logs/alerts.log. CLI overrides the selected file, then defaults.\n"
         "Without --config, config/thresholds.conf is optional.");
}

static bool integer(const char *s, unsigned max, unsigned *out)
{
    uint64_t n;
    if (!isdigit((unsigned char)*s) || !parse_uint(&s, &n) || *s || !n || n > max)
        return false;
    *out = (unsigned)n;
    return true;
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s))
        ++s;
    size_t len = strlen(s);
    while (len && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
    return s;
}

static bool percentage(const char *s, double *out)
{
    char *end;
    errno = 0;
    double n = strtod(s, &end);
    if (errno || *end || !isfinite(n) || n <= 0 || n > 100 ||
        s[strspn(s, "0123456789.")] != '\0')
        return false;
    *out = n;
    return true;
}

static bool path_value(const char *s, char *dest)
{
    if (!*s || strlen(s) >= PATH_CAP || strpbrk(s, "|\r\n\t"))
        return false;
    for (const char *p = s; *p; ++p)
        if (iscntrl((unsigned char)*p))
            return false;
    strcpy(dest, s);
    return true;
}

enum { INTERVAL = 2 * RESOURCE_COUNT, PERSISTENCE, TOP, FILESYSTEM, LOG, KEY_COUNT };
static const char *const keys[KEY_COUNT] = {
    "cpu_warning", "cpu_critical", "ram_warning", "ram_critical",
    "disk_warning", "disk_critical", "swap_warning", "swap_critical",
    "interval_seconds", "persistence_samples", "top_count", "filesystem_path", "log_path"
};

static const char *apply_line(char *line, Config *cfg, bool seen[])
{
    line[strcspn(line, "#")] = '\0';
    char *key = trim(line);
    if (!*key)
        return NULL;
    char *eq = strchr(key, '=');
    if (!eq)
        return "expected key=value";
    *eq = '\0';
    key = trim(key);
    char *value = trim(eq + 1);
    int i = 0;
    while (i < KEY_COUNT && strcmp(key, keys[i]))
        ++i;
    if (i == KEY_COUNT)
        return "unknown key";
    if (seen[i])
        return "duplicate key";
    seen[i] = true;

    bool ok;
    switch (i) {
    case INTERVAL: ok = integer(value, 3600, &cfg->interval); break;
    case PERSISTENCE: ok = integer(value, 10000, &cfg->persistence); break;
    case TOP: ok = integer(value, MAX_TOP, &cfg->top_count); break;
    case FILESYSTEM: ok = path_value(value, cfg->filesystem); break;
    case LOG: ok = path_value(value, cfg->log_path); break;
    default: {
        /* Warning and critical keys are paired in resource order. */
        Limits *limit = &cfg->limits[i / 2];
        ok = percentage(value, i % 2 ? &limit->critical : &limit->warning);
    }
    }
    return ok ? NULL : "invalid or out-of-range value";
}

static bool read_config(const char *path, bool optional, Config *cfg,
                        char *error, size_t size)
{
    FILE *file = fopen(path, "r");
    if (!file) {
        if (optional && errno == ENOENT)
            return true;
        snprintf(error, size, "%s: %s", path, strerror(errno));
        return false;
    }
    bool seen[KEY_COUNT] = {false};
    char line[1024];
    size_t used = 0, number = 1;
    const char *problem = NULL;
    for (;;) {
        int c = fgetc(file);
        if (c == EOF && ferror(file)) {
            problem = "read failed";
            break;
        }
        if (c == '\n' || c == EOF) {
            line[used] = '\0';
            problem = apply_line(line, cfg, seen);
            if (problem || c == EOF)
                break;
            ++number;
            used = 0;
        } else if (!c || used == sizeof line - 1) {
            problem = "NUL byte or line too long";
            break;
        } else {
            line[used++] = (char)c;
        }
    }
    if (fclose(file) && !problem)
        problem = "close failed";
    if (problem) {
        snprintf(error, size, "%s:%zu: %s", path, number, problem);
        return false;
    }
    for (int i = 0; i < RESOURCE_COUNT; ++i) {
        if (cfg->limits[i].warning >= cfg->limits[i].critical) {
            snprintf(error, size, "%s: %s must be below %s", path, keys[2*i], keys[2*i+1]);
            return false;
        }
    }
    return true;
}

ConfigResult load_config(int argc, char **argv, Config *out, char *error, size_t size)
{
    Config cfg = defaults;
    const char *path = NULL;
    unsigned interval = 0, samples = 0;
    if (argc == 2 && !strcmp(argv[1], "--help"))
        return CONFIG_HELP;
    bool sorted = false;
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--plain") && !cfg.plain) {
            cfg.plain = true;
            continue;
        }
        if (!strcmp(arg, "--no-color") && !cfg.no_color) {
            cfg.no_color = true;
            continue;
        }
        const char *value = i + 1 < argc ? argv[i+1] : NULL;
        bool ok = false;
        if (value && !strcmp(arg, "--sort") && !sorted) {
            cfg.sort_memory = !strcmp(value, "memory");
            ok = sorted = cfg.sort_memory || !strcmp(value, "cpu");
        } else if (value && !strcmp(arg, "--config") && !path && *value && strncmp(value, "--", 2)) {
            path = value;
            ok = true;
        } else if (value && !strcmp(arg, "--interval") && !interval) {
            ok = integer(value, 3600, &interval);
        } else if (value && !strcmp(arg, "--samples") && !samples) {
            ok = integer(value, 100000, &samples);
        }
        if (!ok) {
            snprintf(error, size, "invalid or repeated option/value: %s (see --help)", arg);
            return CONFIG_ERROR;
        }
        ++i;
    }
    if (!read_config(path ? path : "config/thresholds.conf", !path, &cfg, error, size))
        return CONFIG_ERROR;
    if (interval)
        cfg.interval = interval;
    if (samples)
        cfg.samples = samples;
    *out = cfg;
    return CONFIG_OK;
}

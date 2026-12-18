#include "config.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static char error[256];
static Config cfg;
static char *args[] = {"monitor", "--config", "test.conf", "--interval", "2",
                       "--samples", "20", NULL};

static void fixture(const char *text)
{
    FILE *f = fopen("test.conf", "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
}

int main(void)
{
    char dir[] = "/tmp/monitor-config-XXXXXX";
    assert(mkdtemp(dir) && chdir(dir) == 0);
    assert(load_config(1, args, &cfg, error, sizeof error) == CONFIG_OK);
    assert(cfg.interval == 1 && cfg.persistence == 5 && cfg.top_count == 5);
    assert(!cfg.samples && !cfg.sort_memory && !cfg.plain && !cfg.no_color);
    char *opts[] = {"monitor", "--plain", "--sort", "memory", "--no-color", "--samples", "3"};
    assert(load_config(7, opts, &cfg, error, sizeof error) == CONFIG_OK);
    assert(cfg.plain && cfg.no_color && cfg.sort_memory && cfg.samples == 3);
    assert(load_config(3, opts, &cfg, error, sizeof error) == CONFIG_ERROR);
    opts[3] = "rss";
    assert(load_config(4, opts, &cfg, error, sizeof error) == CONFIG_ERROR);
    opts[3] = "cpu";
    assert(load_config(4, opts, &cfg, error, sizeof error) == CONFIG_OK && !cfg.sort_memory);
    opts[4] = "--plain";
    assert(load_config(5, opts, &cfg, error, sizeof error) == CONFIG_ERROR);
    assert(cfg.limits[CPU].warning == 80 && cfg.limits[RAM].critical == 95);
    assert(cfg.limits[DISK].warning == 85 && cfg.limits[SWAP].critical == 90);
    assert(!strcmp(cfg.log_path, "logs/alerts.log") && !strcmp(cfg.filesystem, "/"));
    assert(load_config(3, args, &cfg, error, sizeof error) == CONFIG_ERROR);
    fixture("# example\ncpu_warning = 0.5 # low\ncpu_critical=100\n"
            "interval_seconds=3600\npersistence_samples=10000\ntop_count=50\n"
            "filesystem_path=/tmp\nlog_path=my log");
    assert(load_config(3, args, &cfg, error, sizeof error) == CONFIG_OK);
    assert(cfg.interval == 3600 && cfg.top_count == 50 && cfg.persistence == 10000);
    assert(cfg.limits[CPU].warning == 0.5 && cfg.limits[CPU].critical == 100);
    assert(!strcmp(cfg.log_path, "my log") && !strcmp(cfg.filesystem, "/tmp"));
    assert(load_config(7, args, &cfg, error, sizeof error) == CONFIG_OK);
    assert(cfg.interval == 2 && cfg.samples == 20);

    const char *bad[] = {"oops", "typo=1", "cpu_warning=1\ncpu_warning=2",
        "ram_warning=95", "disk_critical=84", "cpu_warning=0", "cpu_critical=101",
        "cpu_warning=NaN", "cpu_warning=inf", "swap_warning=22x", "disk_warning=abc",
        "ram_critical=1e999", "top_count=0", "top_count=51", "top_count=2.5",
        "interval_seconds=0", "interval_seconds=3601", "interval_seconds=-1",
        "persistence_samples=0", "persistence_samples=10001", "log_path=",
        "filesystem_path=  ", "top_count=18446744073709551616"};
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        fixture(bad[i]);
        error[0] = 0;
        assert(load_config(3, args, &cfg, error, sizeof error) == CONFIG_ERROR && *error);
    }
    fixture("top_count=1\npersistence_samples=1");
    args[4] = "0";
    assert(load_config(5, args, &cfg, error, sizeof error) == CONFIG_ERROR);
    args[4] = "1";
    args[6] = "100001";
    assert(load_config(7, args, &cfg, error, sizeof error) == CONFIG_ERROR);
    assert(!unlink("test.conf") && !chdir("/") && !rmdir(dir));
    puts("PASS: config defaults, precedence, paths, validation and missing file");
}

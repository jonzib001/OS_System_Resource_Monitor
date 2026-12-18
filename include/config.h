#ifndef CONFIG_H
#define CONFIG_H
#include <stdbool.h>
#include <stddef.h>

typedef enum { CPU, RAM, DISK, SWAP, RESOURCE_COUNT } Resource;
typedef struct { double warning, critical; } Limits;
enum { MAX_TOP = 50, PATH_CAP = 512 };

typedef struct {
    Limits limits[RESOURCE_COUNT];
    unsigned interval, persistence, top_count, samples;
    bool plain, no_color, sort_memory;
    char filesystem[PATH_CAP], log_path[PATH_CAP];
} Config;

typedef enum { CONFIG_OK, CONFIG_HELP, CONFIG_ERROR } ConfigResult;
ConfigResult load_config(int argc, char **argv, Config *out, char *error, size_t size);
void print_help(void);
#endif

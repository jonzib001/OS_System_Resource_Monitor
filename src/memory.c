#include "memory.h"
#include "utils.h"
#include <string.h>

typedef struct {
    const char *name;
    uint64_t kib;
    bool seen, valid;
} Field;

static void read_field(Field *field, const char *p, const char *end)
{
    if (field->seen) {
        field->valid = false;
        return;
    }
    field->seen = true;
    if (!parse_uint(&p, &field->kib) || (*p != ' ' && *p != '\t'))
        return;
    p += strspn(p, " \t");
    if (strncmp(p, "kB", 2) != 0)
        return;
    p += 2;
    field->valid = p + strspn(p, " \t") == end;
}

static Capacity capacity(Field total, Field available, bool allow_disabled)
{
    Capacity value = {0};
    if (!total.valid || !available.valid || available.kib > total.kib)
        return value;
    if (!total.kib && !allow_disabled)
        return value;

    value.valid = true;
    value.total_kib = total.kib;
    value.available_kib = available.kib;
    value.used_kib = total.kib - available.kib;
    if (total.kib)
        value.percent = 100.0 * value.used_kib / total.kib;
    return value;
}

Memory parse_memory(const char *text)
{
    Field fields[] = {
        {.name = "MemTotal:"}, {.name = "MemAvailable:"},
        {.name = "SwapTotal:"}, {.name = "SwapFree:"}
    };
    while (*text) {
        const char *end = text + strcspn(text, "\n");
        for (size_t i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
            size_t length = strlen(fields[i].name);
            if (strncmp(text, fields[i].name, length) == 0) {
                read_field(&fields[i], text + length, end);
                break;
            }
        }
        text = *end ? end + 1 : end;
    }
    /* Only swap can have a valid total of zero. */
    return (Memory){
        .ram = capacity(fields[0], fields[1], false),
        .swap = capacity(fields[2], fields[3], true)
    };
}

Memory read_memory(void)
{
    char text[65536];
    if (!read_text("/proc/meminfo", text, sizeof text))
        return (Memory){0};
    return parse_memory(text);
}

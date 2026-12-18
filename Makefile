CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
CPPFLAGS = -Iinclude -D_POSIX_C_SOURCE=200809L -MMD -MP
MODULES = build/utils.o build/cpu.o build/memory.o build/disk.o build/system_info.o build/process.o build/config.o build/alerts.o
OBJECTS = build/main.o $(MODULES)
TESTS = build/test_cpu build/test_memory build/test_disk build/test_system_info build/test_process build/test_config build/test_alerts
TEST_OBJECTS = $(addsuffix .o,$(TESTS))

.PHONY: all clean test
all: resource_monitor

resource_monitor: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

test: $(TESTS)
	set -e; for t in $(TESTS); do ./$$t; done

build/test_system_info: LDFLAGS += -Wl,--wrap=sysinfo
build/test_alerts: LDFLAGS += -Wl,--wrap=write

$(TESTS): %: %.o $(MODULES)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/test_%.o: tests/test_%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -UNDEBUG -c $< -o $@

build/%.o: src/%.c | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

build:
	mkdir -p build

# Preserve any unrelated files placed in build/.
clean:
	rm -f resource_monitor $(OBJECTS) $(OBJECTS:.o=.d) $(TESTS) $(TEST_OBJECTS) $(TEST_OBJECTS:.o=.d)
	if test -d build; then rmdir --ignore-fail-on-non-empty build; fi

-include $(OBJECTS:.o=.d) $(TEST_OBJECTS:.o=.d)

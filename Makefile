CC ?= gcc
AR ?= ar
CFLAGS ?= -O2 -g
CSTD := -std=c11
WARN := -Wall -Wextra -Wshadow -Wundef -Wpointer-arith
INCLUDES := -Iinclude -Ideps
X11_CFLAGS := $(shell pkg-config --cflags x11 2>/dev/null)
X11_LIBS := $(shell pkg-config --libs x11 2>/dev/null || echo -lX11)
SHM_LIBS := $(shell pkg-config --libs xext 2>/dev/null || echo -lXext)
LDLIBS := $(X11_LIBS) $(SHM_LIBS) -lm

BUILD := build
LIB := $(BUILD)/libneutrino.a

SRCS := src/nv_core.c src/nv_config.c src/nv_event.c src/nv_platform_x11.c src/nv_render.c src/nv_ui.c src/nv_app.c src/nv_html.c src/nv_html_layout.c
OBJS := $(SRCS:src/%.c=$(BUILD)/%.o)

EXAMPLES := hello counter dashboard showcase html_demo
EXAMPLE_BINS := $(EXAMPLES:%=$(BUILD)/examples/%)

TESTS := test_core test_config test_render test_ui test_html
TEST_BINS := $(TESTS:%=$(BUILD)/tests/%)

BENCH := $(BUILD)/bench/bench_neutrino

.PHONY: all lib examples tests bench run clean install

all: lib examples tests bench

lib: $(LIB)

$(BUILD):
	mkdir -p $(BUILD)/examples $(BUILD)/tests $(BUILD)/bench

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CSTD) $(WARN) $(CFLAGS) $(INCLUDES) $(X11_CFLAGS) -c $< -o $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

$(BUILD)/examples/%: examples/%.c $(LIB) | $(BUILD)
	$(CC) $(CSTD) $(WARN) $(CFLAGS) $(INCLUDES) $< $(LIB) $(LDLIBS) -o $@

$(BUILD)/tests/%: tests/%.c $(LIB) | $(BUILD)
	$(CC) $(CSTD) $(WARN) $(CFLAGS) $(INCLUDES) $< $(LIB) $(LDLIBS) -o $@

$(BENCH): bench/bench_neutrino.c $(LIB) | $(BUILD)
	$(CC) $(CSTD) $(WARN) $(CFLAGS) $(INCLUDES) $< $(LIB) $(LDLIBS) -o $@

examples: $(EXAMPLE_BINS)

tests: $(TEST_BINS)

bench: $(BENCH)

run: $(BUILD)/examples/hello
	./$(BUILD)/examples/hello

test: tests
	@fail=0; \
	for t in $(TEST_BINS); do \
		echo "== $$t"; \
		./$$t || fail=1; \
	done; \
	exit $$fail

install: lib
	mkdir -p $(DESTDIR)/usr/local/lib $(DESTDIR)/usr/local/include/neutrino
	cp $(LIB) $(DESTDIR)/usr/local/lib/
	cp include/neutrino/*.h $(DESTDIR)/usr/local/include/neutrino/

clean:
	rm -rf $(BUILD)

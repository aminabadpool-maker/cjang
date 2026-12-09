CC ?= gcc
CFLAGS ?= -O3 -Wall -Wextra -std=c11 -Iinclude -DCJANG_BRIDGE_CLI_NO_MAIN
TARGET := build/cjangd
SRCS := $(wildcard src/*.c)
OBJS := $(SRCS:src/%.c=build/%.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build

RELEASE_CFLAGS ?= -std=c11 -O3 -DNDEBUG -Wall -Wextra -Werror -Iinclude -DCJANG_BRIDGE_CLI_NO_MAIN
RELEASE_LDFLAGS ?= -lpthread
RELEASE_DIR := build/release
RELEASE_TARGET := $(RELEASE_DIR)/cjangd
RELEASE_OBJS := $(SRCS:src/%.c=$(RELEASE_DIR)/%.o)

.PHONY: release clean-release

release: $(RELEASE_TARGET)

$(RELEASE_TARGET): $(RELEASE_OBJS)
	$(CC) $(RELEASE_CFLAGS) -o $@ $^ $(RELEASE_LDFLAGS)

$(RELEASE_DIR)/%.o: src/%.c
	@mkdir -p $(RELEASE_DIR)
	$(CC) $(RELEASE_CFLAGS) -c -o $@ $<

clean-release:
	rm -rf $(RELEASE_DIR)

# --- Optional Sets (disabled by default; enable per user choice) ---
CJANG_OPT_VEC ?= 0
CJANG_OPT_LEGACY_DB ?= 0
CJANG_OPT_CUSTOM ?= 0

OPT_DEFINES :=
OPT_LDFLAGS :=

ifeq ($(CJANG_OPT_VEC),1)
OPT_DEFINES += -DCJANG_OPT_VEC
OPT_LDFLAGS += -lm
endif

ifeq ($(CJANG_OPT_LEGACY_DB),1)
OPT_DEFINES += -DCJANG_OPT_LEGACY_DB
endif

ifeq ($(CJANG_OPT_CUSTOM),1)
OPT_DEFINES += -DCJANG_OPT_CUSTOM
endif

RELEASE_CFLAGS += $(OPT_DEFINES)
RELEASE_LDFLAGS += $(OPT_LDFLAGS)

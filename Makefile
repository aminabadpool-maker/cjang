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


VEC_TMP ?= $(if $(TMPDIR),$(TMPDIR),$(if $(PREFIX),$(PREFIX)/tmp,/tmp))
VEC_SRCS := src/cj_note_vec_v1.c src/cj_note_vec_hook_v1.c
VEC_TESTS := tests/test_cj_note_vec_v1.c tests/test_cj_note_vec_hook_v1.c

test-vec: build
	@mkdir -p "$(VEC_TMP)"
	$(CC) -std=c11 -Wall -Wextra -Werror -O2 -Iinclude \
		src/cj_note_vec_v1.c tests/test_cj_note_vec_v1.c -lm -o build/test_cj_note_vec_v1
	TMPDIR="$(VEC_TMP)" ./build/test_cj_note_vec_v1
	$(CC) -std=c11 -Wall -Wextra -Werror -O2 -Iinclude \
		$(VEC_SRCS) tests/test_cj_note_vec_hook_v1.c -lpthread -lm -o build/test_cj_note_vec_hook_v1
	TMPDIR="$(VEC_TMP)" ./build/test_cj_note_vec_hook_v1

	TMPDIR="$(VEC_TMP)" bash ./scripts/smoke_notes_search.sh
test-vec-san: build
	@mkdir -p "$(VEC_TMP)"
	$(CC) -std=c11 -Wall -Wextra -Werror -g -O1 -fsanitize=address,undefined -Iinclude \
		$(VEC_SRCS) tests/test_cj_note_vec_hook_v1.c -lpthread -lm -o build/test_cj_note_vec_hook_v1_san
	TMPDIR="$(VEC_TMP)" ./build/test_cj_note_vec_hook_v1_san

# cj_note_vec_sync_v1 targets
VEC_SYNC_CFLAGS := -std=c11 -Wall -Wextra -Werror -O2 -Iinclude
VEC_SYNC_SAN_CFLAGS := -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude

.PHONY: test-vec-sync test-vec-sync-san
test-vec-sync:
	mkdir -p build
	$(CC) $(VEC_SYNC_CFLAGS) src/cj_note_vec_sync_v1.c tests/test_cj_note_vec_sync_v1.c -lpthread -o build/test_cj_note_vec_sync_v1
	./build/test_cj_note_vec_sync_v1

test-vec-sync-san:
	mkdir -p build
	$(CC) $(VEC_SYNC_SAN_CFLAGS) src/cj_note_vec_sync_v1.c tests/test_cj_note_vec_sync_v1.c -lpthread -o build/test_cj_note_vec_sync_v1_san
	./build/test_cj_note_vec_sync_v1_san

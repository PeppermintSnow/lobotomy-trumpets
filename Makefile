# tools
CC ?= gcc
WAYLAND_SCANNER ?= wayland-scanner

# dirs
SRC_DIR := src
BUILD_DIR := build
GEN_DIR := build/gen
OBJ_DIR := build/obj
BENCH_DIR := benchmark

# flags
CFLAGS ?= -Wall -Wextra -I$(GEN_DIR)
LDFLAGS ?= -lwayland-client -lpng -lasound

# protocol files
WLR_SHELL_XML ?= /usr/share/wlr-protocols/unstable/wlr-layer-shell-unstable-v1.xml
WLR_SHELL_HDR := $(GEN_DIR)/wlr-layer-shell-unstable-v1-client.h
WLR_SHELL_SRC := $(GEN_DIR)/wlr-layer-shell-unstable-v1-protocol.c

XDG_SHELL_XML ?= /usr/share/wayland-protocols/stable/xdg-shell/xdg-shell.xml
XDG_SHELL_HDR := $(GEN_DIR)/xdg-shell-client.h
XDG_SHELL_SRC := $(GEN_DIR)/xdg-shell-protocol.c

# build artifacts
SRCS := $(shell find $(SRC_DIR) -name "*.c")
OBJS := $(SRCS:$(SRC_DIR)/%.c=$(OBJ_DIR)/%.o) \
        $(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o \
        $(OBJ_DIR)/xdg-shell-protocol.o

BENCH_SRCS := $(shell find $(BENCH_DIR) -name "*.c")
BENCH_BINS := $(BENCH_SRCS:$(BENCH_DIR)/%.c=$(BUILD_DIR)/%)

TARGET := $(BUILD_DIR)/lobotomy-trumpet

.PHONY: all clean bench

all: $(TARGET)

# protocol gen

$(XDG_SHELL_HDR): $(XDG_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(XDG_SHELL_SRC): $(XDG_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(WLR_SHELL_HDR): $(WLR_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(WLR_SHELL_SRC): $(WLR_SHELL_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

# benchmarks

$(BUILD_DIR)/bench_audio: $(BENCH_DIR)/bench_audio.c $(SRC_DIR)/audio/trumpet_play.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -O2 -g $^ -o $@ $(LDFLAGS) -pthread

bench: $(BENCH_BINS)
	for bin in $(BENCH_BINS); do \
		echo "--- $$bin ---"; \
		"$$bin"; \
	done

# compiling

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(WLR_SHELL_HDR) $(XDG_SHELL_HDR)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o: $(WLR_SHELL_SRC) $(WLR_SHELL_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/xdg-shell-protocol.o: $(XDG_SHELL_SRC) $(XDG_SHELL_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# linking

$(TARGET): $(OBJS)
	mkdir -p $(BUILD_DIR)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)

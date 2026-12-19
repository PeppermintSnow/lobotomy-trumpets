# tools
CC ?= gcc
WAYLAND_SCANNER ?= wayland-scanner

# dirs
SRC_DIR := src
BUILD_DIR := build
GEN_DIR := build/gen
OBJ_DIR := build/obj
BENCH_DIR := benchmark
SYSD_DIR := systemd
SCRIPT_DIR := scripts
ASSETS_DIR := assets

SYSD_USER_DIR := $(HOME)/.config/systemd/user
INSTALL_BIN_DIR := $(HOME)/.local/bin/lobotomy-trumpets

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

SYSD_SRCS := $(wildcard $(SYSD_DIR)/*)
SCRIPT_SRCS := $(wildcard $(SCRIPT_DIR)/*)
SYSD_UNITS := $(addprefix $(SYSD_USER_DIR)/,$(notdir $(SYSD_SRCS)))

TARGET := $(BUILD_DIR)/lobotomy-trumpet

.PHONY: all clean bench systemd-install systemd-uninstall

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

# systemd
systemd-install: $(TARGET)
	mkdir -p $(INSTALL_BIN_DIR)
	cp $(TARGET) $(INSTALL_BIN_DIR)
	cp $(SCRIPT_SRCS) $(INSTALL_BIN_DIR)
	cp -r $(ASSETS_DIR) $(INSTALL_BIN_DIR)
	mkdir -p $(SYSD_USER_DIR)
	cp $(SYSD_SRCS) $(SYSD_USER_DIR)
	systemctl --user daemon-reload
	systemd-analyze --user verify $(notdir $(SYSD_SRCS))
	systemctl --user enable --now lobotomy-trumpets.timer

systemd-uninstall:
	systemctl --user disable --now $(notdir $(SYSD_SRCS))
	rm -rf $(INSTALL_BIN_DIR)
	rm $(SYSD_UNITS)

# clean
clean:
	rm -rf $(BUILD_DIR)

# tools
CC ?= gcc
WAYLAND_SCANNER ?= wayland-scanner

# dirs
SRC_DIR := src
BUILD_DIR := build
GEN_DIR := build/gen
OBJ_DIR := build/obj

# flags
CFLAGS ?= -Wall -Wextra -I$(GEN_DIR)
LDFLAGS ?= -lwayland-client

# protocol files
PROTO_XML ?= wlr-layer-shell-unstable-v1.xml
PROTO_HDR := $(GEN_DIR)/wlr-layer-shell-unstable-v1-client.h
PROTO_SRC := $(GEN_DIR)/wlr-layer-shell-unstable-v1-protocol.c

# build artifacts
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS)) \
        $(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o
TARGET := $(BUILD_DIR)/lobotomy-trumpet

.PHONY: all clean

all: $(TARGET)

$(PROTO_HDR): $(PROTO_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) client-header $< $@

$(PROTO_SRC): $(PROTO_XML)
	mkdir -p $(GEN_DIR)
	$(WAYLAND_SCANNER) private-code $< $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c $(PROTO_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/wlr-layer-shell-unstable-v1-protocol.o: $(PROTO_SRC) $(PROTO_HDR)
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	mkdir -p $(BUILD_DIR)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD_DIR)

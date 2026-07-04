# Makefile -- build system for link / linkd
#
# Design notes:
#   * Two executables share a common object-file base (common + net
#     layers); each links in exactly one of server/ or client/.
#   * Object files are placed under build/ and mirror the src/ tree
#     so build/ can be wiped with a single `rm -rf build`.
#   * Warnings are treated as errors project-wide: a warning here is
#     a bug, not a style nit.

CC      := clang
STD     := -std=c23
WARN    := -Wall -Wextra -Wpedantic -Werror
CFLAGS  ?= $(STD) $(WARN) -O2 -g
# Strict standard modes (-std=c23) suppress glibc's POSIX declarations
# unless a feature-test macro asks for them explicitly. _POSIX_C_SOURCE
# covers everything this project uses (getaddrinfo, sigaction, getopt,
# strtok_r's friends, etc.) without pulling in nonstandard GNU
# extensions.
CPPFLAGS := -Iinclude -D_POSIX_C_SOURCE=200809L
LDFLAGS ?=

BUILD_DIR := build
SRC_DIR   := src

COMMON_SRCS := $(SRC_DIR)/common/log.c
NET_SRCS    := $(SRC_DIR)/net/socket.c
SERVER_SRCS := $(SRC_DIR)/server/server.c
CLIENT_SRCS := $(SRC_DIR)/client/client.c

LINKD_SRCS := $(SRC_DIR)/main_linkd.c $(SERVER_SRCS) $(NET_SRCS) $(COMMON_SRCS)
LINK_SRCS  := $(SRC_DIR)/main_link.c $(CLIENT_SRCS) $(NET_SRCS) $(COMMON_SRCS)

LINKD_OBJS := $(LINKD_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
LINK_OBJS  := $(LINK_SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

TEST_BIN := $(BUILD_DIR)/test_log

.PHONY: all clean format test

all: linkd link

linkd: $(LINKD_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

link: $(LINK_OBJS)
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): tests/test_log.c $(COMMON_SRCS)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -o $@ $^

clean:
	rm -rf $(BUILD_DIR) linkd link

format:
	clang-format -i $(shell find $(SRC_DIR) include -name '*.c' -o -name '*.h')

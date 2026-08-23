CC       ?= gcc
CFLAGS   ?= -Wall -Wextra -O2 -g
INCLUDES  = -I./include
BUILD_DIR = ./build

SRC_DIR = ./src
SRCS  = $(wildcard $(SRC_DIR)/collections/*.c) \
        $(wildcard $(SRC_DIR)/memory/*.c) \
        $(wildcard $(SRC_DIR)/ptr/*.c) \
        $(wildcard $(SRC_DIR)/async/*.c) \
        $(wildcard $(SRC_DIR)/loggers/*.c) \
        $(wildcard $(SRC_DIR)/utils/*.c)

SRCS += $(SRC_DIR)/async/platform/$(shell uname | tr A-Z a-z)_epoll.c

OBJS = $(SRCS:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)
LIB  = $(BUILD_DIR)/libcstl.a

TEST_DIR = ./tests/unit
TEST_SRCS = $(wildcard $(TEST_DIR)/*.c)
TEST_BINS = $(patsubst $(TEST_DIR)/test_%.c,$(BUILD_DIR)/test_%,$(TEST_SRCS))

BENCH_DIR = ./tests/benchmarks
BENCH_SRCS = $(wildcard $(BENCH_DIR)/*.c)
BENCH_BINS = $(patsubst $(BENCH_DIR)/bench_%.c,$(BUILD_DIR)/bench_%,$(BENCH_SRCS))

.PHONY: all build test unit-test bench benchmarks clean

all: build

build: $(LIB)

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

unit-test: test
test: $(TEST_BINS)
	@set -e; \
	for bin in $(TEST_BINS); do \
		echo "Running $$bin..."; \
		$$bin; \
	done

$(BUILD_DIR)/test_%: $(TEST_DIR)/test_%.c $(LIB)
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) $< -o $@ -L$(BUILD_DIR) -lcstl

test-%: $(BUILD_DIR)/test_%
	@$(BUILD_DIR)/test_$*

bench benchmarks: $(BENCH_BINS)
	@set -e; \
	for bin in $(BENCH_BINS); do \
		echo "Running $$bin..."; \
		$$bin; \
	done

$(BUILD_DIR)/bench_%: $(BENCH_DIR)/bench_%.c $(LIB)
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(INCLUDES) $< -o $@ -L$(BUILD_DIR) -lcstl

bench-%: $(BUILD_DIR)/bench_%
	@$(BUILD_DIR)/bench_$*

clean:
	rm -rf $(BUILD_DIR)

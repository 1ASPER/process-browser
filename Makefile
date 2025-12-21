# Makefile
CC = gcc
CFLAGS = -Wall -Wextra -Werror -g -std=gnu99 -Isrc
LDFLAGS = -lncurses

SRC_DIR = src
BUILD_DIR = build
TEST_DIR = tests

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

TARGET = proc_browser
TEST_TARGET = run_unit_tests

all: $(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET)

test: $(TARGET) $(TEST_TARGET)
	@echo ""
	@./$(TEST_TARGET)
	@chmod +x $(TEST_DIR)/run_tests.sh
	@./$(TEST_DIR)/run_tests.sh

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(TEST_TARGET): $(TEST_DIR)/test_core.c $(BUILD_DIR)/process_info.o
	$(CC) $(CFLAGS) $(TEST_DIR)/test_core.c $(BUILD_DIR)/process_info.o -o $@

-include $(DEPS)

.PHONY: all clean test
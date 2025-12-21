# Makefile for Process Browser
# Follows standard structure: Variables, Targets, Recipes

# --- Compiler Settings ---
CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -g -std=gnu99 -Isrc
LDFLAGS = -lncurses

# --- Directories ---
SRC_DIR   = src
BUILD_DIR = build
TEST_DIR  = tests

# --- Files ---
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

# --- Targets ---
TARGET      = proc_browser
TEST_TARGET = run_unit_tests

# --- Main Rules ---
all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking $(TARGET)..."
	$(CC) $(OBJS) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# --- Testing Rules ---
test: $(TARGET) $(TEST_TARGET)
	@echo ""
	@echo "=== Starting Test Suite ==="
	@./$(TEST_TARGET)
	@chmod +x $(TEST_DIR)/run_tests.sh
	@./$(TEST_DIR)/run_tests.sh

$(TEST_TARGET): $(TEST_DIR)/test_core.c $(BUILD_DIR)/process_info.o
	@echo "Building Unit Tests..."
	$(CC) $(CFLAGS) $(TEST_DIR)/test_core.c $(BUILD_DIR)/process_info.o -o $@

# --- Cleanup ---
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(BUILD_DIR) $(TARGET) $(TEST_TARGET)

# Include dependencies (header changes trigger rebuild)
-include $(DEPS)

.PHONY: all clean test
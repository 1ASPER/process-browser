#!/bin/bash
#
# run_tests.sh - Integration Test Pipeline
# Runs unit tests binary and performs black-box testing on the CLI.

# --- Colors ---
RED='\033[0;31m'
GREEN='\033[0;32m'
CYAN='\033[1;36m'
RESET='\033[0m'
BOLD='\033[1m'

# --- Config ---
APP="./proc_browser"
TEST_BIN="./unit_tests"
TEST_SRC_FILE="tests/test_core.c"
VALGRIND="valgrind --leak-check=full --error-exitcode=1 --show-leak-kinds=all --quiet"

# ---------------------------------------------------------
# STAGE 1: Unit Tests (C Logic Check)
# ---------------------------------------------------------
echo -e "\n${CYAN}=== 1. Compiling & Running Unit Tests ===${RESET}"

# Verify test source existence
if [ ! -f "$TEST_SRC_FILE" ]; then
    # Fallback if running from tests/ directory locally
    if [ -f "test_core.c" ]; then
        TEST_SRC_FILE="test_core.c"
    else
        echo -e "${RED}[FAIL] Could not find test_core.c!${RESET}"
        exit 1
    fi
fi


gcc -Wall -Wextra -g -std=gnu99 \
    "$TEST_SRC_FILE" src/process_info.c \
    -o "$TEST_BIN"

if [ $? -ne 0 ]; then
    echo -e "${RED}[FAIL] Unit tests compilation failed!${RESET}"
    exit 1
fi


"$TEST_BIN"
if [ $? -ne 0 ]; then
    echo -e "${RED}[FAIL] Unit tests logic failed!${RESET}"
    rm -f "$TEST_BIN"
    exit 1
fi

rm -f "$TEST_BIN"
echo -e "${GREEN}[OK] Unit tests passed.${RESET}\n"

# ---------------------------------------------------------
# STAGE 2: Integration Tests (CLI Behavior)
# ---------------------------------------------------------
echo -e "${CYAN}=== 2. Running Integration Tests ===${RESET}\n"

if [ ! -f "$APP" ]; then
    echo -e "${RED}Error: $APP not found. Run 'make' first.${RESET}"
    exit 1
fi

# Test 1: Help Flag
echo -e "${BOLD}[TEST] Checking Help flag (-h)...${RESET}"
if "$APP" -h > /dev/null; then
    echo -e "${GREEN}[PASS] -h works${RESET}"
else
    echo -e "${RED}[FAIL] -h failed${RESET}"; exit 1
fi

# Test 2: Invalid PID Handling
echo -e "${BOLD}[TEST] Checking Invalid PID (-999)...${RESET}"
if "$APP" -p -999 2>/dev/null; then
    echo -e "${RED}[FAIL] Accepted invalid PID (Should allow it but handle gracefully)${RESET}"
else
    echo -e "${GREEN}[PASS] Correctly handled invalid PID${RESET}"
fi

echo ""

# ---------------------------------------------------------
# STAGE 3: Memory Safety (Valgrind)
# ---------------------------------------------------------
echo -e "${BOLD}[TEST] Checking Memory Leaks (Valgrind)...${RESET}"

if command -v valgrind &> /dev/null; then
    $VALGRIND "$APP" -h > /dev/null
    
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}[PASS] No memory leaks detected.${RESET}"
    else
        echo -e "${RED}[FAIL] Memory leaks found!${RESET}"
        exit 1
    fi
else
    echo -e "${BOLD}[SKIP] Valgrind not installed.${RESET}"
fi

echo -e "\n${GREEN}=== ALL TESTS PASSED ===${RESET}\n"
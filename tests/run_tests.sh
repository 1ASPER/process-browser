#!/bin/bash
APP=./proc_browser
VALGRIND="valgrind --leak-check=full --error-exitcode=1 --show-leak-kinds=all"

RED='\033[0;31m'
GREEN='\033[0;32m'
CYAN='\033[1;36m'
RESET='\033[0m'
BOLD='\033[1m'

echo -e "\n${CYAN}=== Running Integration Tests ===${RESET}\n"

if [ ! -f "$APP" ]; then
    echo -e "${RED}Error: $APP not found. Run 'make' first.${RESET}"
    exit 1
fi

echo -e "${BOLD}[TEST] Checking Help flag (-h)...${RESET}"
$APP -h > /dev/null
if [ $? -eq 0 ]; then
    echo -e "${GREEN}[PASS] -h works${RESET}"
else
    echo -e "${RED}[FAIL] -h failed${RESET}"; exit 1
fi
echo ""

echo -e "${BOLD}[TEST] Checking Invalid PID (-999)...${RESET}"
$APP -p -999 2>/dev/null
if [ $? -ne 0 ]; then
    echo -e "${GREEN}[PASS] Correctly rejected invalid PID${RESET}"
else
    echo -e "${RED}[FAIL] Accepted invalid PID${RESET}"; exit 1
fi
echo ""

echo -e "${BOLD}[TEST] Checking Memory Leaks (Valgrind)...${RESET}"
if command -v valgrind &> /dev/null; then
    $VALGRIND $APP > /dev/null 2>&1
    if [ $? -eq 0 ]; then
        echo -e "${GREEN}[PASS] No memory leaks detected.${RESET}"
    else
        echo -e "${RED}[FAIL] Memory leaks detected!${RESET}"
        $VALGRIND $APP > /dev/null
        exit 1
    fi
else
    echo -e "${CYAN}[SKIP] Valgrind not installed.${RESET}"
fi
echo ""

echo -e "${GREEN}=== Integration Tests Completed ===${RESET}\n"
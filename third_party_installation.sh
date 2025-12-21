#!/bin/bash
#
# third_party_installation.sh
# Detects OS and installs ncurses development libraries.

set -e # Exit immediately if a command exits with a non-zero status

echo ">>> Checking system for ncurses library..."

# Determine privilege escalation method
SUDO=""
if [ "$(id -u)" -ne 0 ]; then
    SUDO="sudo"
fi

if [ -f /etc/debian_version ]; then
    # Debian / Ubuntu / Mint
    echo "Detected: Debian-based system"
    $SUDO apt-get update -qq
    $SUDO apt-get install -y libncurses5-dev libncursesw5-dev

elif [ -f /etc/redhat-release ]; then
    # RHEL / Fedora / CentOS
    echo "Detected: RedHat-based system"
    $SUDO dnf install -y ncurses-devel

else
    echo "Error: Unsupported distribution."
    echo "Please install 'ncurses-dev' manually for your OS."
    exit 1
fi

echo ">>> Dependencies installed successfully."
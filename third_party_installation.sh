#!/bin/bash
# third_party_installation.sh

echo "Checking for ncurses library..."

# Определяем команду для повышения прав
if [ "$(id -u)" -eq 0 ]; then
    # Мы уже root (как в Docker)
    SUDO=""
else
    # Мы не root, нужен sudo
    SUDO="sudo"
fi

if [ -f /etc/debian_version ]; then
    # Debian / Ubuntu
    $SUDO apt-get update
    $SUDO apt-get install -y libncurses5-dev libncursesw5-dev
elif [ -f /etc/redhat-release ]; then
    # RHEL / Fedora
    $SUDO dnf install -y ncurses-devel
else
    echo "Unsupported distribution. Please install ncurses manually."
    exit 1
fi

echo "Dependencies installed."
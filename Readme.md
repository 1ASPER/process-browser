# Process Browser

![Language](https://img.shields.io/badge/language-C-00599C?style=for-the-badge&logo=c&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Linux-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![License](https://img.shields.io/badge/license-MIT-green?style=for-the-badge)
![Build Status](https://img.shields.io/badge/build-passing-success?style=for-the-badge)

![Docker](https://img.shields.io/badge/docker-supported-2496ED?style=flat-square&logo=docker&logoColor=white)
![Code Style](https://img.shields.io/badge/code%20style-Linux%20Kernel-black?style=flat-square&logo=linux&logoColor=white)

**Process Browser** is a lightweight, high-performance utility for monitoring and managing processes on Linux systems.  
The program interacts directly with the Linux `/proc` pseudo-filesystem to provide detailed resource usage statistics without heavy external dependencies.  
It features both a robust CLI for automation and an interactive TUI (Text-Based User Interface) for convenient real-time monitoring.

---

## Key Features

### CLI (Command Line Interface)

- **Instant Snapshot:** Displays a tabular list of all currently running processes.
- **Detailed Inspection:** View extended information about a specific process (PID, PPID, State, RSS, CPU times).
- **Process Management:** Send `SIGTERM` (polite kill) and `SIGKILL` (force kill) signals.

### TUI (Interactive Mode)

- **Live Monitoring:** Automatically refreshes the process list (1 Hz frequency) with CPU usage calculation.
- **Sorting:** Cycle through sorting modes based on 5 criteria:
  - `PID` (Process ID)
  - `PPID` (Parent Process ID)
  - `RSS` (Resident Set Size / Physical Memory)
  - `NAME` (Command Name)
  - `CPU` (CPU Usage %)
- **Filtering:** Real-time search/filtering by process name or PID.
- **Interactive Killing:** Terminate processes directly from the list.
- **Efficiency:** Minimal resource footprint using `ncurses`.

---

## Installation & Build

### Option 1: Native Build (Linux)

You need `gcc`, `make`, and `ncurses` development libraries.

#### Ubuntu / Debian / Mint

```bash
sudo apt update && sudo apt install -y build-essential libncurses-dev
```

#### Build

```bash
git clone https://github.com/programming-fundamentals-nup-2025/examproject1-1ASPER
cd process-browser
make
```

---

### Option 2: Docker (Recommended for Dev/Testing)

You can build and run the project in an isolated container.  
This guarantees the correct environment and tools.

#### 1. Build the image

```bash
docker build -t proc-browser .
```

#### 2. Run the container

Since the app reads `/proc`, you must share the host's PID namespace (`--pid=host`)  
to see real system processes, or run it isolated to see only container processes.

```bash
# Run TUI inside Docker (listing container processes)
docker run -it --rm proc-browser ./proc_browser --tui

# Run TUI seeing HOST processes (requires --pid=host)
docker run -it --rm --pid=host proc-browser ./proc_browser --tui
```

---

## Usage

### 1. Interactive Mode (TUI)

Launch the visual interface:

```bash
./proc_browser --tui
```

#### Controls

| Key | Action |
|-----|--------|
| s | Cycle sort mode (PID → PPID → RSS → NAME → CPU) |
| f | Enable filter mode (type to search by Name/PID) |
| k | Terminate: ask for PID to send SIGTERM |
| K | Force kill: ask for PID to send SIGKILL |
| ↑ / ↓ | Scroll up / down |
| Enter | Confirm action (filter or kill) |
| Esc | Cancel input / clear filter |
| q | Quit |

---

### 2. Command Line Mode (CLI)

List all processes:

```bash
./proc_browser
```

Inspect a specific process (e.g. PID 1234):

```bash
./proc_browser -p 1234
```

Terminate a process (SIGTERM):

```bash
./proc_browser -k 1234
```

Force kill a process (SIGKILL):

```bash
./proc_browser -K 1234
```

Show help:

```bash
./proc_browser --help
```

---

### Manual Page

The project includes a Unix manual page:

```bash
man ./man/proc_browser.1
```


## Testing

The project includes a suite of unit and integration tests.

Run the full test pipeline (native or inside Docker):

```bash
./run_tests.sh
```

This script will:

- Compile and run unit tests (sorting, list management, signals).
- Run integration tests (CLI arguments and error handling).
- Check for memory leaks using `valgrind` (if installed).

---


## Project Structure

```text
.
├── src/
│   ├── main.c           # Entry point and CLI argument parsing
│   ├── process_info.c   # /proc parsing logic and memory management
│   ├── process_info.h   # Data structures and API documentation
│   ├── tui.c            # ncurses interface rendering
│   └── tui.h            # TUI headers
├── tests/
│   ├── test_core.c      # Unit tests implementation
│   └── run_tests.sh     # CI / test pipeline script
├── Makefile             # Build configuration
├── Dockerfile           # Container definition
└── README.md            # Documentation
```

---

## License

This project is licensed under the MIT License.  
See the LICENSE file for details.

---

Developed for educational purposes to demonstrate low-level Linux system programming  
and adherence to the Linux Kernel Coding Style.

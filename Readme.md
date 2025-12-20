[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/c-Tbil6P)


# Process Browser

A terminal-based utility for inspecting running processes in Linux.
The program reads data from the `/proc` filesystem and provides a structured view
of process information, including real-time monitoring and basic process control.

## Features

### 1. Process Discovery & Inspection (List + Details)
- **Description:**
  The program scans `/proc` to discover running processes and displays them in a table.
  It also supports inspecting a single process in detail by reading standard `/proc/<pid>/...`
  entries (e.g., `status`, `cmdline`, `statm`), providing additional metadata such as
  memory-related values and command line.
- **Acceptance criteria:**
  - Running `./proc_browser` prints a process table.
  - The table contains at minimum: PID, process name, and process state.
  - Running `./proc_browser -p <PID>` prints extended information for that PID.
  - If `<PID>` does not exist or cannot be accessed, the program prints a clear error message
    and exits with a non-zero status.
  - Invalid or partially unreadable `/proc` entries are handled gracefully (no crashes).

---

### 2. Process Control (Termination)
- **Description:**
  The program allows terminating a process by PID using the `kill()` system call.
  By default it sends SIGTERM, with an option to use SIGKILL when explicitly requested.
- **Acceptance criteria:**
  - Running `./proc_browser -k <PID>` sends SIGTERM to the given PID.
  - Running `./proc_browser -k <PID> --signal kill` (or an equivalent flag) sends SIGKILL.
  - If the operation succeeds, the user receives confirmation.
  - If the PID is invalid or permissions are insufficient, the program prints a clear error message
    and exits with a non-zero status.

---

### 3. Interactive TUI Monitor with Sorting & Filtering (Mandatory)
- **Description:**
  The program provides a terminal UI (TUI) mode for monitoring processes in real time.
  The TUI refreshes the process list periodically and allows the user to interactively
  navigate, sort, and filter the process list (e.g., by PID, CPU usage, memory usage, or name).
- **Acceptance criteria:**
  - Running `./proc_browser --tui` starts an interactive interface.
  - The process list refreshes automatically at a fixed interval (configurable or default).
  - The user can change sorting mode in the TUI (at least: PID and memory; CPU if implemented).
  - The user can apply a name filter in the TUI (substring match).
  - Exiting the TUI restores the terminal state correctly (no broken terminal settings).




## Dependencies

- GCC
- Make

## Build Instructions

1. Clone the repository:
```bash
git clone 
cd project-name
```

2. Build the project:
```bash
make
```

3. Run tests:
```bash
make test
```

## Usage Examples

```bash
./program_name [arguments]
```

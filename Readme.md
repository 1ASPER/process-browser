[![Review Assignment Due Date](https://classroom.github.com/assets/deadline-readme-button-22041afd0340ce965d47ae6ef1cefeee28c7c493a6346c4f15d667ab976d596c.svg)](https://classroom.github.com/a/c-Tbil6P)


# Process Browser

A terminal-based utility for inspecting running processes in Linux.  
The program reads data from the `/proc` filesystem and provides a structured view
of process information, along with several inspection and control features.


## Features

### 1. Process Listing
- **Description:**  
  Scans the `/proc` directory, detects all active processes, and displays them in a table.
  The table includes basic process information such as PID, name, and state.
- **Acceptance criteria:**  
  - Running `./proc_browser` prints a table containing all running processes.  
  - At least: PID, process name, and process state must be present.  
  - Invalid or inaccessible `/proc` entries must be handled gracefully.

---

### 2. Detailed Process Information
- **Description:**  
  Allows the user to inspect extended information for a specific process.  
  Data is retrieved from `/proc/<pid>/status`, `/proc/<pid>/statm`, and `/proc/<pid>/cmdline`.
- **Acceptance criteria:**  
  - Running `./proc_browser -p <PID>` prints detailed information.  
  - If the PID does not exist, the program shows a clear error message.  

---

### 3. Process Termination
- **Description:**  
  Provides a way to terminate processes using the `kill()` system call (SIGTERM by default).
- **Acceptance criteria:**  
  - Running `./proc_browser -k <PID>` sends SIGTERM to the process.  
  - If the operation succeeds, the user receives confirmation.  
  - If insufficient permissions or invalid PID, an error message is shown.

---

### 4. Sorting and Filtering
- **Description:**  
  Supports sorting the process list by PID, CPU usage, or memory usage.  
  Also enables filtering processes by partial name match.
- **Acceptance criteria:**  
  - `--sort pid|cpu|mem` sorts the output accordingly.  
  - `--filter <substring>` shows only processes whose name contains the substring.

---

### 5. (Optional?) TUI Mode
- **Description:**  
  An optional ncurses-based terminal UI mode that displays processes in real time.
- **Acceptance criteria:**  
  - Running `./proc_browser --tui` starts an interactive interface.  
  - The process list updates periodically.  
  - Exiting the TUI mode restores the terminal state correctly.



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

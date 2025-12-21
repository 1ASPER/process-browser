/**
 * process_info.h - Core structures and prototypes for process management.
 *
 * Defines the data structures used to store process information (PID,
 * memory, CPU usage) and the function prototypes for system data collection.
 */

#ifndef PROCESS_INFO_H
#define PROCESS_INFO_H

#include <sys/types.h>

/**
 * enum sort_type - Defines the available sorting criteria for the process list.
 * @SORT_PID:  Sort by Process ID (ascending).
 * @SORT_PPID: Sort by Parent Process ID (ascending).
 * @SORT_MEM:  Sort by Resident Set Size (memory usage, descending).
 * @SORT_NAME: Sort alphabetically by executable name.
 * @SORT_CPU:  Sort by CPU usage percentage (descending).
 */
enum sort_type { SORT_PID, SORT_PPID, SORT_MEM, SORT_NAME, SORT_CPU };

/**
 * struct proc_info - Represents a snapshot of a single process.
 * @pid:         Process ID.
 * @ppid:        Parent Process ID.
 * @state:       Process state char (R=Running, S=Sleeping, Z=Zombie, etc.).
 * @vsz:         Virtual Memory Size (currently unused in TUI).
 * @rss:         Resident Set Size in pages.
 * @utime:       User mode time in clock ticks.
 * @stime:       Kernel mode time in clock ticks.
 * @cpu_percent: Calculated CPU usage percentage since last refresh.
 * @name:        Process name (comm) parsed from /proc/[pid]/stat.
 */
struct proc_info {
	pid_t pid;
	pid_t ppid;
	char state;
	unsigned long vsz;
	long rss;

	/* CPU Calculation Fields */
	unsigned long long utime;
	unsigned long long stime;
	float cpu_percent;

	char name[256];
};

/**
 * struct proc_list - A dynamic array container for process snapshots.
 * @procs:    Pointer to the array of process structs.
 * @count:    Current number of processes in the list.
 * @capacity: Current allocated capacity of the array.
 */
struct proc_list {
	struct proc_info *procs;
	size_t count;
	size_t capacity;
};

/* --- API Prototypes --- */

/**
 * send_process_signal() - Sends a signal to a specific process.
 * @pid:    The target Process ID.
 * @signal: The signal number (e.g., SIGTERM, SIGKILL).
 *
 * Return: 0 on success, -1 on failure (sets errno).
 */
int send_process_signal(pid_t pid, int signal);

/**
 * proc_list_init() - Initializes a process list structure.
 * @list: Pointer to the proc_list to initialize.
 *
 * Allocates initial memory for the process array.
 *
 * Return: 0 on success, -1 on allocation failure.
 */
int proc_list_init(struct proc_list *list);

/**
 * proc_list_free() - Frees the memory associated with a process list.
 * @list: Pointer to the proc_list to free.
 *
 * Safe to call on NULL or already freed lists. Sets pointers to NULL.
 */
void proc_list_free(struct proc_list *list);

/**
 * proc_list_refresh() - Scans /proc to populate the process list.
 * @list: Pointer to the proc_list to populate.
 *
 * Reads /proc directory, parses /proc/[pid]/stat for every numeric entry,
 * and updates the list. Resizes memory dynamically if needed.
 *
 * Return: 0 on success, -1 on failure (e.g., /proc not accessible).
 */
int proc_list_refresh(struct proc_list *list);

/**
 * proc_list_sort() - Sorts the process list based on the selected criteria.
 * @list:      Pointer to the proc_list to sort.
 * @sort_mode: One of the SORT_* enum values.
 *
 * Uses qsort() internally with specific comparators.
 */
void proc_list_sort(struct proc_list *list, int sort_mode);

/**
 * print_process_table() - Prints a formatted table of all processes to stdout.
 *
 * Used for the non-interactive mode. Scans, prints headers, and prints
 * rows for all active processes.
 */
void print_process_table(void);

/**
 * print_process_details() - Prints detailed information about a specific PID.
 * @pid: The process ID to inspect.
 *
 * Reads /proc/[pid]/stat and formats the output for the user.
 */
void print_process_details(pid_t pid);

#endif /* PROCESS_INFO_H */
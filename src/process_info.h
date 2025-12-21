/**
 * @file process_info.h
 * @brief Public interface for process management structures and functions.
 *
 * This header defines the core data structures for storing process information
 * and exports functions for listing, sorting, and managing system processes.
 */

#ifndef PROCESS_INFO_H
#define PROCESS_INFO_H

#include <sys/types.h>

/**
 * @enum sort_type
 * @brief Supported criteria for sorting the process list.
 */
enum sort_type {
	SORT_PID,   /**< Sort by Process ID (Ascending) */
	SORT_PPID,  /**< Sort by Parent Process ID (Ascending) */
	SORT_MEM,   /**< Sort by Memory Usage/RSS (Descending) */
	SORT_NAME   /**< Sort by Command Name (Alphabetical) */
};

/**
 * @struct proc_info
 * @brief Metadata snapshot for a single process.
 */
struct proc_info {
	pid_t pid;         /**< Process ID */
	pid_t ppid;        /**< Parent Process ID */
	char state;        /**< Process state (R=Running, S=Sleeping, Z=Zombie, etc.) */
	unsigned long vsz; /**< Virtual Memory Size (in bytes) */
	long rss;          /**< Resident Set Size (number of pages) */
	char name[256];    /**< Process command name (from /proc/[pid]/stat) */
};

/**
 * @struct proc_list
 * @brief Dynamic container for a list of processes.
 */
struct proc_list {
	struct proc_info *procs; /**< Pointer to the dynamic array of processes */
	size_t count;            /**< Number of active elements in the array */
	size_t capacity;         /**< Total allocated capacity of the array */
};

/* --- Display Functions --- */

/**
 * @brief Prints a formatted table of all running processes to stdout.
 *
 * This function initializes a list, refreshes it from /proc, prints the header
 * and rows, and then frees the memory.
 */
void print_process_table(void);

/**
 * @brief Prints detailed information for a specific process.
 *
 * @param pid The Process ID to inspect.
 */
void print_process_details(pid_t pid);

/* --- System Operations --- */

/**
 * @brief Sends a POSIX signal to a specific process.
 *
 * @param pid The target Process ID.
 * @param signal The signal number (e.g., SIGTERM, SIGKILL).
 * @return 0 on success.
 * @return -1 on failure (and prints perror).
 */
int send_process_signal(pid_t pid, int signal);

/* --- List Management Functions --- */

/**
 * @brief Initializes a process list structure.
 *
 * Allocates initial memory for the internal array.
 *
 * @param list Pointer to the `proc_list` structure to initialize.
 * @return 0 on success.
 * @return -1 if memory allocation fails.
 */
int proc_list_init(struct proc_list *list);

/**
 * @brief Frees all memory associated with a process list.
 *
 * Safe to call even if the list is already empty or NULL.
 *
 * @param list Pointer to the `proc_list` structure to free.
 */
void proc_list_free(struct proc_list *list);

/**
 * @brief Scans /proc and populates the list with running processes.
 *
 * This function clears the current list and re-reads the system state.
 * It handles memory reallocation automatically if the number of processes grows.
 *
 * @param list Pointer to the `proc_list` structure to update.
 * @return 0 on success.
 * @return -1 on critical errors (e.g., cannot open /proc, malloc fail).
 */
int proc_list_refresh(struct proc_list *list);

/**
 * @brief Sorts the process list based on the specified criteria.
 *
 * Uses qsort internally.
 *
 * @param list Pointer to the `proc_list` structure.
 * @param type The sorting criterion (PID, PPID, MEM, NAME).
 */
void proc_list_sort(struct proc_list *list, enum sort_type type);

#endif
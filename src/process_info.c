/**
 * @file process_info.c
 * @brief Implementation of process retrieval, parsing, and management logic.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dirent.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include "process_info.h"

/* --- Helper Functions --- */

/**
 * @brief Checks if a string represents a valid integer number.
 *
 * used to filter directories in /proc (we only want PIDs, not 'sys', 'net', etc.).
 *
 * @param str The string to check.
 * @return 1 if the string contains only digits.
 * @return 0 if the string contains non-digits or is empty.
 */
static int is_numeric(const char *str)
{
	if (!str || *str == '\0')
		return 0;
	while (*str) {
		if (!isdigit(*str))
			return 0;
		str++;
	}
	return 1;
}

/* --- Comparators for qsort --- */

/**
 * @brief Comparator for sorting by PID (Ascending).
 * @param a Pointer to first proc_info.
 * @param b Pointer to second proc_info.
 * @return <0 if a < b, 0 if a == b, >0 if a > b.
 */
static int compare_pid(const void *a, const void *b)
{
	const struct proc_info *pa = (const struct proc_info *)a;
	const struct proc_info *pb = (const struct proc_info *)b;
	return pa->pid - pb->pid;
}

/**
 * @brief Comparator for sorting by PPID (Ascending).
 * @param a Pointer to first proc_info.
 * @param b Pointer to second proc_info.
 * @return Difference between PPIDs.
 */
static int compare_ppid(const void *a, const void *b)
{
	const struct proc_info *pa = (const struct proc_info *)a;
	const struct proc_info *pb = (const struct proc_info *)b;
	return pa->ppid - pb->ppid;
}

/**
 * @brief Comparator for sorting by Memory RSS (Descending).
 *
 * Note: Logic is reversed (b - a) to achieve descending order.
 *
 * @param a Pointer to first proc_info.
 * @param b Pointer to second proc_info.
 * @return 1 if b > a, -1 if b < a, 0 if equal.
 */
static int compare_mem(const void *a, const void *b)
{
	const struct proc_info *pa = (const struct proc_info *)a;
	const struct proc_info *pb = (const struct proc_info *)b;
	
	if (pb->rss > pa->rss) return 1;
	if (pb->rss < pa->rss) return -1;
	return 0;
}

/**
 * @brief Comparator for sorting by Name (Alphabetical, Case-Sensitive).
 * @param a Pointer to first proc_info.
 * @param b Pointer to second proc_info.
 * @return <0, 0, or >0 based on strcmp result.
 */
static int compare_name(const void *a, const void *b)
{
	const struct proc_info *pa = (const struct proc_info *)a;
	const struct proc_info *pb = (const struct proc_info *)b;
	return strcmp(pa->name, pb->name);
}

/* --- Core Logic --- */

/**
 * @brief Reads and parses the /proc/[pid]/stat file.
 *
 * The stat file contains process details on a single line.
 * This function extracts PID, Name, State, PPID, and RSS.
 *
 * @param pid The ID of the process to read.
 * @param info Pointer to the structure where data will be written.
 * @return 0 on success.
 * @return -1 if the file cannot be opened or parsed (e.g., process finished).
 */
static int read_proc_details(pid_t pid, struct proc_info *info)
{
	char path[256];
	char buffer[1024];
	FILE *f;
	char *token;
	int i;

	snprintf(path, sizeof(path), "/proc/%d/stat", pid);
	f = fopen(path, "r");
	if (!f) return -1;

	if (!fgets(buffer, sizeof(buffer), f)) {
		fclose(f);
		return -1;
	}
	fclose(f);

	/* 1. PID */
	token = strtok(buffer, " ");
	if (!token) return -1;
	info->pid = atoi(token);

	/* 2. Name (enclosed in parentheses) */
	token = strtok(NULL, " ");
	if (!token) return -1;
	
	/* Remove parentheses */
	strncpy(info->name, token + 1, sizeof(info->name) - 1);
	info->name[sizeof(info->name) - 1] = '\0';
	size_t len = strlen(info->name);
	if (len > 0 && info->name[len - 1] == ')')
		info->name[len - 1] = '\0';

	/* 3. State */
	token = strtok(NULL, " ");
	info->state = token ? token[0] : '?';

	/* 4. PPID */
	token = strtok(NULL, " ");
	info->ppid = token ? atoi(token) : 0;

	/* Skip fields 5-23 */
	for (i = 0; i < 19; i++)
		strtok(NULL, " ");

	/* 24. RSS (Resident Set Size) in pages */
	token = strtok(NULL, " ");
	info->rss = token ? atol(token) : 0;

	return 0;
}

int proc_list_init(struct proc_list *list)
{
	if (!list) return -1;
	list->count = 0;
	list->capacity = 128;
	list->procs = malloc(list->capacity * sizeof(struct proc_info));
	return (list->procs == NULL) ? -1 : 0;
}

void proc_list_free(struct proc_list *list)
{
	if (list && list->procs) {
		free(list->procs);
		list->procs = NULL;
		list->count = 0;
		list->capacity = 0;
	}
}

int proc_list_refresh(struct proc_list *list)
{
	DIR *dir;
	struct dirent *entry;
	struct proc_info temp_info;
	size_t new_cap;
	struct proc_info *new_ptr;

	if (!list || !list->procs) return -1;

	list->count = 0;
	dir = opendir("/proc");
	if (!dir) return -1;

	while ((entry = readdir(dir)) != NULL) {
		/* Filter: only numeric directories are processes */
		if (!is_numeric(entry->d_name))
			continue;

		if (read_proc_details(atoi(entry->d_name), &temp_info) == 0) {
			/* Resize buffer if full */
			if (list->count >= list->capacity) {
				new_cap = list->capacity * 2;
				new_ptr = realloc(list->procs,
						  new_cap * sizeof(struct proc_info));
				if (!new_ptr) {
					closedir(dir);
					return -1;
				}
				list->procs = new_ptr;
				list->capacity = new_cap;
			}
			list->procs[list->count++] = temp_info;
		}
	}
	closedir(dir);
	return 0;
}

void proc_list_sort(struct proc_list *list, enum sort_type type)
{
	if (!list || !list->procs || list->count == 0)
		return;

	switch (type) {
	case SORT_PID:
		qsort(list->procs, list->count,
		      sizeof(struct proc_info), compare_pid);
		break;
	case SORT_PPID:
		qsort(list->procs, list->count,
		      sizeof(struct proc_info), compare_ppid);
		break;
	case SORT_MEM:
		qsort(list->procs, list->count,
		      sizeof(struct proc_info), compare_mem);
		break;
	case SORT_NAME:
		qsort(list->procs, list->count,
		      sizeof(struct proc_info), compare_name);
		break;
	}
}

void print_process_table(void)
{
	struct proc_list list;
	size_t i;

	if (proc_list_init(&list) != 0) {
		fprintf(stderr, "Memory allocation error\n");
		return;
	}

	if (proc_list_refresh(&list) != 0) {
		fprintf(stderr, "Failed to scan /proc\n");
		proc_list_free(&list);
		return;
	}

	printf("%-8s %-10s %-6s %-12s %s\n",
	       "PID", "PPID", "STATE", "RSS(pages)", "NAME");
	printf("----------------------------------------------------\n");

	for (i = 0; i < list.count; i++) {
		printf("%-8d %-10d %-6c %-12ld %s\n",
		       list.procs[i].pid,
		       list.procs[i].ppid,
		       list.procs[i].state,
		       list.procs[i].rss,
		       list.procs[i].name);
	}

	proc_list_free(&list);
}

void print_process_details(pid_t pid)
{
	struct proc_info info;
	if (read_proc_details(pid, &info) == 0) {
		printf("PID:   %d\n", info.pid);
		printf("Name:  %s\n", info.name);
		printf("State: %c\n", info.state);
		printf("PPID:  %d\n", info.ppid);
		printf("RSS:   %ld pages\n", info.rss);
	} else {
		fprintf(stderr, "Process %d not found.\n", pid);
	}
}

int send_process_signal(pid_t pid, int signal)
{
	if (kill(pid, signal) == 0) {
		printf("Signal %d sent to PID %d.\n", signal, pid);
		return 0;
	} else {
		perror("kill");
		return -1;
	}
}
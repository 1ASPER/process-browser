/**
 * process_info.c - Implementation of process scanning and management logic.
 *
 * Reads raw data from the Linux /proc pseudo-filesystem, parses standard
 * formats, and manages dynamic memory for process lists.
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

/**
 * is_numeric() - Checks if a string consists entirely of digits.
 * @str: The string to check.
 *
 * Return: 1 if the string contains only digits, 0 otherwise.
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

/**
 * send_process_signal() - Sends a POSIX signal to a process.
 * @pid: Target PID.
 * @signal: Signal number (SIGTERM, SIGKILL, etc).
 */
int send_process_signal(pid_t pid, int signal)
{
	if (kill(pid, signal) == 0)
		return 0;

	perror("Error sending signal");
	return -1;
}

/* --- Comparators for qsort --- */

static int compare_pid(const void *a, const void *b)
{
	return ((const struct proc_info *)a)->pid -
	       ((const struct proc_info *)b)->pid;
}

static int compare_ppid(const void *a, const void *b)
{
	return ((const struct proc_info *)a)->ppid -
	       ((const struct proc_info *)b)->ppid;
}

static int compare_mem(const void *a, const void *b)
{
	long diff = ((const struct proc_info *)b)->rss -
		    ((const struct proc_info *)a)->rss;
	return (diff > 0) - (diff < 0);
}

static int compare_name(const void *a, const void *b)
{
	return strcasecmp(((const struct proc_info *)a)->name,
			  ((const struct proc_info *)b)->name);
}

static int compare_cpu(const void *a, const void *b)
{
	float diff = ((const struct proc_info *)b)->cpu_percent -
		     ((const struct proc_info *)a)->cpu_percent;
	return (diff > 0.0f) - (diff < 0.0f);
}

/* --- List Management --- */

int proc_list_init(struct proc_list *list)
{
	list->capacity = 128;
	list->count = 0;
	list->procs = malloc(list->capacity * sizeof(struct proc_info));

	if (!list->procs)
		return -1;

	return 0;
}

void proc_list_free(struct proc_list *list)
{
	if (list->procs) {
		free(list->procs);
		list->procs = NULL;
	}
	list->count = 0;
	list->capacity = 0;
}

int proc_list_refresh(struct proc_list *list)
{
	DIR *dir;
	struct dirent *ent;
	char path[512];
	FILE *fp;

	/* Reset count but keep allocated memory to minimize reallocs */
	list->count = 0;

	dir = opendir("/proc");
	if (!dir)
		return -1;

	while ((ent = readdir(dir)) != NULL) {
		/* Skip non-numeric entries (system files like 'cpuinfo') */
		if (!is_numeric(ent->d_name))
			continue;

		pid_t pid = atoi(ent->d_name);
		snprintf(path, sizeof(path), "/proc/%d/stat", pid);

		fp = fopen(path, "r");
		if (fp) {
			/* Resize buffer if necessary */
			if (list->count >= list->capacity) {
				struct proc_info *new_ptr;

				list->capacity *= 2;
				new_ptr = realloc(list->procs,
						  list->capacity *
						      sizeof(struct proc_info));
				if (!new_ptr) {
					fclose(fp);
					closedir(dir);
					return -1;
				}
				list->procs = new_ptr;
			}

			struct proc_info *p = &list->procs[list->count];
			char comm[256];
			char state;
			int ppid;
			unsigned long long utime = 0, stime = 0;
			long rss = 0;

			/*
			 * Parse /proc/[pid]/stat.
			 * We skip many fields using %*d to extract only:
			 * comm (name), state, ppid, utime, stime, rss.
			 */
			if (fscanf(fp,
				   "%*d %s %c %d %*d %*d %*d %*d %*u %*u %*u "
				   "%*u %*u %llu %llu %*d %*d %*d %*d %*d %*d "
				   "%*u %*u %ld",
				   comm, &state, &ppid, &utime, &stime,
				   &rss) >= 1) {

				size_t len = strlen(comm);

				/* Clean parentheses from process name: (bash)
				 * -> bash */
				if (len > 2 && comm[0] == '(' &&
				    comm[len - 1] == ')') {
					comm[len - 1] = '\0';
					strcpy(p->name, comm + 1);
				} else {
					strcpy(p->name, comm);
				}

				p->pid = pid;
				p->state = state;
				p->ppid = ppid;
				p->rss = rss;
				p->utime = utime;
				p->stime = stime;
				p->cpu_percent =
				    0.0f; /* Calculated in TUI loop */

				list->count++;
			}
			fclose(fp);
		}
	}
	closedir(dir);
	return 0;
}

void proc_list_sort(struct proc_list *list, int sort_mode)
{
	switch (sort_mode) {
	case SORT_PID:
		qsort(list->procs, list->count, sizeof(struct proc_info),
		      compare_pid);
		break;
	case SORT_PPID:
		qsort(list->procs, list->count, sizeof(struct proc_info),
		      compare_ppid);
		break;
	case SORT_MEM:
		qsort(list->procs, list->count, sizeof(struct proc_info),
		      compare_mem);
		break;
	case SORT_NAME:
		qsort(list->procs, list->count, sizeof(struct proc_info),
		      compare_name);
		break;
	case SORT_CPU:
		qsort(list->procs, list->count, sizeof(struct proc_info),
		      compare_cpu);
		break;
	}
}

void print_process_table(void)
{
	struct proc_list list;
	size_t i;

	if (proc_list_init(&list) != 0)
		return;

	if (proc_list_refresh(&list) != 0) {
		proc_list_free(&list);
		return;
	}

	printf("%-8s %-10s %-6s %-12s %s\n", "PID", "PPID", "STATE",
	       "RSS(pages)", "NAME");
	printf("----------------------------------------------------\n");

	for (i = 0; i < list.count; i++) {
		printf("%-8d %-10d %-6c %-12ld %s\n", list.procs[i].pid,
		       list.procs[i].ppid, list.procs[i].state,
		       list.procs[i].rss, list.procs[i].name);
	}
	proc_list_free(&list);
}

void print_process_details(pid_t pid)
{
	char path[256];
	FILE *fp;
	char comm[256];
	char state;
	int ppid;
	unsigned long long utime = 0, stime = 0;
	long rss = 0;

	snprintf(path, sizeof(path), "/proc/%d/stat", pid);
	fp = fopen(path, "r");
	if (!fp) {
		fprintf(stderr,
			"Error: Process %d not found or access denied.\n", pid);
		return;
	}

	if (fscanf(fp,
		   "%*d %s %c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %llu %llu "
		   "%*d %*d %*d %*d %*d %*d %*u %*u %ld",
		   comm, &state, &ppid, &utime, &stime, &rss) >= 1) {

		size_t len = strlen(comm);

		if (len > 2 && comm[0] == '(' && comm[len - 1] == ')') {
			comm[len - 1] = '\0';
			char *tmp = comm + 1;
			memmove(comm, tmp, len - 2);
			comm[len - 2] = '\0';
		}

		printf("Process Details for PID: %d\n", pid);
		printf("-----------------------------\n");
		printf("Name:   %s\n", comm);
		printf("State:  %c\n", state);
		printf("PPID:   %d\n", ppid);
		printf("RSS:    %ld pages\n", rss);
		printf("Times:  User=%llu ticks, Kernel=%llu ticks\n", utime,
		       stime);
	} else {
		fprintf(stderr, "Failed to parse process info for PID %d.\n",
			pid);
	}

	fclose(fp);
}
/**
 * test_core.c - Unit tests for process_info logic.
 *
 * Checks internal data structures, list management, and sorting logic
 * independent of the actual /proc filesystem.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <errno.h>
#include "../src/process_info.h"

#define COL_RESET	"\033[0m"
#define COL_RED		"\033[1;31m"
#define COL_GREEN	"\033[1;32m"
#define COL_CYAN	"\033[1;36m"

/*
 * ASSERT macro: Checks condition, prints error and exits if false.
 * Uses do-while(0) for safe macro expansion.
 */
#define ASSERT(expr, msg)						\
	do {								\
		if (!(expr)) {						\
			fprintf(stderr, "%s[FAIL]%s %s: %s\n",		\
				COL_RED, COL_RESET, __func__, msg);	\
			exit(1);					\
		}							\
	} while (0)

#define PASS() printf("%s[PASS]%s %s\n", COL_GREEN, COL_RESET, __func__)

/**
 * test_list_init_free() - Verify memory management of the list.
 */
static void test_list_init_free(void)
{
	struct proc_list list;

	ASSERT(proc_list_init(&list) == 0, "Failed to init list");
	ASSERT(list.procs != NULL, "Buffer is NULL after init");
	
	proc_list_free(&list);
	
	ASSERT(list.procs == NULL, "Buffer is not NULL after free");
	PASS();
}

/**
 * test_sorting() - Verify sorting logic for PIDs and Memory.
 */
static void test_sorting(void)
{
	struct proc_list list;
	
	proc_list_init(&list);

	/* Mock data injection */
	list.procs = realloc(list.procs, 3 * sizeof(struct proc_info));
	list.count = 3;

	list.procs[0].pid = 100; list.procs[0].rss = 1024;
	list.procs[1].pid = 50;  list.procs[1].rss = 2048;
	list.procs[2].pid = 10;  list.procs[2].rss = 512;

	/* Test Sort by PID (Ascending) */
	proc_list_sort(&list, SORT_PID);
	ASSERT(list.procs[0].pid == 10, "Sort PID failed (idx 0)");
	ASSERT(list.procs[1].pid == 50, "Sort PID failed (idx 1)");
	ASSERT(list.procs[2].pid == 100, "Sort PID failed (idx 2)");

	/* Test Sort by RSS (Descending) */
	proc_list_sort(&list, SORT_MEM);
	ASSERT(list.procs[0].rss == 2048, "Sort MEM failed (idx 0)");
	ASSERT(list.procs[1].rss == 1024, "Sort MEM failed (idx 1)");
	ASSERT(list.procs[2].rss == 512,  "Sort MEM failed (idx 2)");

	proc_list_free(&list);
	PASS();
}

/**
 * test_killing() - Verify signal sending wrapper logic.
 * Note: Uses fork() to create disposable processes.
 */
static void test_killing(void)
{
	pid_t pid;
	int status;
	int res;

	/* 1. Test SIGTERM (Polite kill) */
	pid = fork();
	if (pid == 0) {
		/* Child: sleep and wait for death */
		execlp("sleep", "sleep", "10", NULL);
		exit(1);
	} else {
		/* Parent: wait a bit to ensure child started */
		usleep(100000); 

		res = send_process_signal(pid, SIGTERM);
		ASSERT(res == 0, "Failed to send SIGTERM");

		waitpid(pid, &status, 0);

		if (WIFSIGNALED(status)) {
			ASSERT(WTERMSIG(status) == SIGTERM,
			       "Child died, but not from SIGTERM");
		}
	}

	/* 2. Test SIGKILL (Force kill) */
	pid = fork();
	if (pid == 0) {
		execlp("sleep", "sleep", "10", NULL);
		exit(1);
	} else {
		usleep(100000);

		res = send_process_signal(pid, SIGKILL);
		ASSERT(res == 0, "Failed to send SIGKILL");

		waitpid(pid, &status, 0);

		if (WIFSIGNALED(status)) {
			ASSERT(WTERMSIG(status) == SIGKILL,
			       "Child died, but not from SIGKILL");
		}
	}

	PASS();
}

int main(void)
{
	printf("\n%s=== Running Unit Tests ===%s\n", COL_CYAN, COL_RESET);
	test_list_init_free();
	test_sorting();
	test_killing();
	printf("%s=== All Unit Tests Passed ===%s\n\n", COL_CYAN, COL_RESET);
	return 0;
}
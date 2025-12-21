/**
 * @file test_core.c
 * @brief Unit tests for process_info logic.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../src/process_info.h"

#define COL_RESET "\033[0m"
#define COL_RED   "\033[1;31m"
#define COL_GREEN "\033[1;32m"
#define COL_CYAN  "\033[1;36m"

#define ASSERT(expr, msg) \
	do { \
		if (!(expr)) { \
			fprintf(stderr, "%s[FAIL]%s %s: %s\n", \
				COL_RED, COL_RESET, __func__, msg); \
			exit(1); \
		} \
	} while (0)

#define PASS() \
	printf("%s[PASS]%s %s\n", COL_GREEN, COL_RESET, __func__)

void test_list_init_free(void)
{
	struct proc_list list;
	ASSERT(proc_list_init(&list) == 0, "Failed to init list");
	ASSERT(list.procs != NULL, "Buffer is NULL after init");
	proc_list_free(&list);
	ASSERT(list.procs == NULL, "Buffer is not NULL after free");
	PASS();
}

void test_sorting(void)
{
	struct proc_list list;
	proc_list_init(&list);

	/* Mock Data: 
	 * 0: Zebra (PID 100, RSS 500, PPID 1)
	 * 1: Apple (PID 200, RSS 100, PPID 50)
	 * 2: Bash  (PID 50,  RSS 1000, PPID 1)
	 */
	list.procs[0].pid = 100; list.procs[0].ppid = 1;  list.procs[0].rss = 500;
	strcpy(list.procs[0].name, "Zebra");

	list.procs[1].pid = 200; list.procs[1].ppid = 50; list.procs[1].rss = 100;
	strcpy(list.procs[1].name, "Apple");

	list.procs[2].pid = 50;  list.procs[2].ppid = 1;  list.procs[2].rss = 1000;
	strcpy(list.procs[2].name, "Bash");

	list.count = 3;

	/* 1. PID Sort (Ascending): 50, 100, 200 */
	proc_list_sort(&list, SORT_PID);
	ASSERT(list.procs[0].pid == 50, "PID sort failed (0)");
	ASSERT(list.procs[2].pid == 200, "PID sort failed (2)");

	/* 2. MEM Sort (Descending): 1000, 500, 100 */
	proc_list_sort(&list, SORT_MEM);
	ASSERT(list.procs[0].rss == 1000, "MEM sort failed (0)");
	ASSERT(list.procs[2].rss == 100, "MEM sort failed (2)");

	/* 3. NAME Sort (Alphabetical): Apple, Bash, Zebra */
	proc_list_sort(&list, SORT_NAME);
	ASSERT(strcmp(list.procs[0].name, "Apple") == 0, "NAME sort failed (Apple)");
	ASSERT(strcmp(list.procs[2].name, "Zebra") == 0, "NAME sort failed (Zebra)");

	/* 4. PPID Sort (Ascending): 1, 1, 50 */
	proc_list_sort(&list, SORT_PPID);
	ASSERT(list.procs[2].ppid == 50, "PPID sort failed (last should be 50)");

	proc_list_free(&list);
	PASS();
}

void test_real_scan(void)
{
	struct proc_list list;
	ASSERT(proc_list_init(&list) == 0, "Init failed");
	if (proc_list_refresh(&list) == 0) {
		ASSERT(list.count > 0, "/proc scan returned 0 processes");
	}
	proc_list_free(&list);
	PASS();
}

int main(void)
{
	printf("\n%s=== Running Unit Tests ===%s\n\n", COL_CYAN, COL_RESET);
	test_list_init_free();
	test_sorting();
	test_real_scan();
	printf("\n%s=== All Unit Tests Passed ===%s\n", COL_GREEN, COL_RESET);
	return 0;
}
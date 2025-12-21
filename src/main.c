/**
 * @file main.c
 * @brief Entry point for the Process Browser application.
 *
 * Handles command-line arguments parsing (getopt_long) and routing to
 * List, Inspect, Kill, or TUI modes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <signal.h>
#include "process_info.h"
#include "tui.h"

/**
 * @brief Displays the help message to stdout.
 * @param prog_name The name of the binary (argv[0]).
 */
static void print_usage(const char *prog_name)
{
	printf("Usage: %s [options]\n", prog_name);
	printf("Options:\n");
	printf("  (no args)       List all running processes\n");
	printf("  -p <pid>        Inspect process details\n");
	printf("  -k <pid>        Kill process (default: SIGTERM)\n");
	printf("  --signal <type> Signal for -k ('kill'=SIGKILL, 'term'=SIGTERM)\n");
	printf("  --tui           Start interactive mode\n");
	printf("  -h              Show this help\n");
}

/**
 * @brief Application entry point.
 *
 * @param argc Argument count.
 * @param argv Argument vector.
 * @return 0 on success.
 * @return 1 on invalid arguments or execution failure.
 */
int main(int argc, char *argv[])
{
	int opt;
	int option_index = 0;
	int target_pid = -1;
	int action_inspect = 0;
	int action_kill = 0;
	int action_tui = 0;
	int signal_to_send = SIGTERM;

	static struct option long_options[] = {
		{"tui", no_argument, 0, 't'},
		{"signal", required_argument, 0, 's'},
		{"help", no_argument, 0, 'h'},
		{0, 0, 0, 0}
	};

	if (argc < 2) {
		print_process_table();
		return 0;
	}

	while ((opt = getopt_long(argc, argv, "p:k:s:th",
			long_options, &option_index)) != -1) {
		switch (opt) {
		case 'p':
			target_pid = atoi(optarg);
			action_inspect = 1;
			break;
		case 'k':
			target_pid = atoi(optarg);
			action_kill = 1;
			break;
		case 's':
			if (strcmp(optarg, "kill") == 0)
				signal_to_send = SIGKILL;
			else if (strcmp(optarg, "term") == 0)
				signal_to_send = SIGTERM;
			else
				fprintf(stderr, "Unknown signal: %s (using SIGTERM)\n", optarg);
			break;
		case 't':
			action_tui = 1;
			break;
		case 'h':
			print_usage(argv[0]);
			return 0;
		default:
			print_usage(argv[0]);
			return 1;
		}
	}

	if (action_tui) {
		start_tui();
		return 0;
	}

	if ((action_inspect || action_kill) && target_pid <= 0) {
		fprintf(stderr, "Error: Invalid or missing PID.\n");
		return 1;
	}

	if (action_kill) {
		return send_process_signal(target_pid, signal_to_send);
	}

	if (action_inspect) {
		print_process_details(target_pid);
		return 0;
	}

	print_process_table();
	return 0;
}
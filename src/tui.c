/**
 * tui.c - Implementation of the ncurses-based interactive interface.
 *
 * This module handles the Text-based User Interface (TUI). It is responsible
 * for initializing ncurses, the main event loop, handling user keystrokes,
 * and rendering the process list with real-time updates.
 */

#include <ncurses.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/time.h>
#include <time.h>
#include "process_info.h"
#include "tui.h"

#define KEY_ESCAPE 27

/* Color Pair IDs used for conditional formatting */
#define CP_RED    1
#define CP_YELLOW 2

/**
 * draw_header() - Draws the main column headers at the top of the screen.
 *
 * Renders the header row with bold text and inverted colors for better
 * visibility. The column widths here must match the printf formatting
 * used in the main loop.
 */
static void draw_header(void)
{
	int x;
	
	attron(A_BOLD | A_REVERSE);
	/* Note: "RSS(pages)" width (12) matches the data column width */
	mvprintw(0, 0, "%-8s %-8s %-6s %-12s %-6s %s",
		 "PID", "PPID", "STATE", "RSS(pages)", "CPU%", "NAME");

	/* Fill the rest of the line with background color */
	for (x = getcurx(stdscr); x < COLS; x++)
		addch(' ');

	attroff(A_BOLD | A_REVERSE);
}

/**
 * get_sort_name() - Returns the string representation of the current sort mode.
 * @sort_mode: The current sort criteria (enum sort_type).
 *
 * Helper function to display the active sort mode in the status bar.
 *
 * Return: String literal ("PID", "RSS", etc.) corresponding to the mode.
 */
static const char *get_sort_name(int sort_mode)
{
	switch (sort_mode) {
	case SORT_PID:
		return "PID";
	case SORT_PPID:
		return "PPID";
	case SORT_MEM:
		return "RSS"; /* Display "RSS" to match the column header */
	case SORT_NAME:
		return "NAME";
	case SORT_CPU:
		return "CPU";
	default:
		return "UNKNOWN";
	}
}

/**
 * draw_status_bar() - Renders the bottom status bar and input prompt.
 * @sort_mode:   Current sort criterion to display.
 * @filter:      Current active filter string (if any).
 * @kill_mode:   Boolean flag, true if user is currently typing a PID to kill.
 * @kill_buf:    Buffer containing the PID digits being typed.
 * @count:       Total number of processes currently listed.
 * @signal_type: Signal to send if kill is confirmed (SIGTERM or SIGKILL).
 *
 * Draws the bottom line of the screen. It changes appearance based on
 * the current mode (Normal, Filter Input, or Kill Input).
 *
 * Return: The x-coordinate where the cursor should be placed (if input is active),
 * or 0 if no input is expected.
 */
static int draw_status_bar(int sort_mode, const char *filter, int kill_mode,
			   const char *kill_buf, int count, int signal_type)
{
	int row = LINES - 1;
	int x;
	int input_start_x = 0;

	attron(A_REVERSE);

	/* Clear the status line before drawing */
	move(row, 0);
	for (x = 0; x < COLS; x++)
		addch(' ');
	move(row, 0);

	if (kill_mode) {
		/* Render Kill Mode Prompt with visual warning */
		if (signal_type == SIGKILL) {
			if (has_colors())
				attron(COLOR_PAIR(CP_RED));
			attron(A_BOLD | A_BLINK);
			printw(" FORCE KILL (SIG9) PID: ");
			attroff(A_BLINK);
		} else {
			if (has_colors())
				attron(COLOR_PAIR(CP_YELLOW));
			attron(A_BOLD);
			printw(" TERMINATE (SIG15) PID: ");
		}

		attroff(A_BOLD);
		if (has_colors()) {
			attroff(COLOR_PAIR(CP_RED));
			attroff(COLOR_PAIR(CP_YELLOW));
		}

		/* Continue inverted background for input area */
		attron(A_REVERSE);
		printw("%s (Enter=Confirm, Esc=Cancel) ", kill_buf);
		input_start_x = getcurx(stdscr);
	} else {
		/* Render Standard Mode Status */
		printw(" [q]Quit [s]Sort [k]Term [K]ForceKill | Mode:%s (%d) | Filter: ",
		       get_sort_name(sort_mode), count);
		printw("%s", filter);
		input_start_x = getcurx(stdscr);
	}

	attroff(A_REVERSE);
	return input_start_x;
}

/**
 * get_time_sec() - Helper to get current monotonic time in seconds.
 *
 * Used for calculating time deltas for CPU usage percentages.
 *
 * Return: Current time as a double (seconds + microseconds).
 */
static double get_time_sec(void)
{
	struct timeval tv;
	
	gettimeofday(&tv, NULL);
	return tv.tv_sec + tv.tv_usec / 1000000.0;
}

/**
 * start_tui() - Starts the interactive TUI mode.
 *
 * Initializes ncurses context, handles the main application loop,
 * performs periodic process list refreshes, calculates CPU usage,
 * and processes user input (keyboard events).
 *
 * The function manages two process lists (current and previous) to
 * calculate CPU usage deltas.
 *
 * This function blocks until the user requests to exit.
 */
void start_tui(void)
{
	struct proc_list plist;
	struct proc_list prev_plist;
	struct proc_list temp_list;

	int running = 1;
	int ch;
	int row;
	size_t i, j;
	int sort_mode = SORT_PID;

	int scroll_offset = 0;
	int max_rows;

	double time_now, time_prev, time_delta;
	long clk_tck = sysconf(_SC_CLK_TCK);

	char filter[256] = {0};
	int filter_mode = 0;
	size_t len;

	int kill_mode = 0;
	int current_signal = SIGTERM;
	char kill_buffer[32] = {0};
	int input_cursor_x = 0;

	if (proc_list_init(&plist) != 0 || proc_list_init(&prev_plist) != 0)
		return;

	/* Initialize ncurses */
	initscr();
	cbreak();
	noecho();
	curs_set(0); /* Hide hardware cursor by default */
	keypad(stdscr, TRUE);
	timeout(1000); /* 1 second refresh rate (block for max 1000ms) */

	if (has_colors()) {
		start_color();
		init_pair(CP_RED, COLOR_RED, COLOR_BLACK);
		init_pair(CP_YELLOW, COLOR_YELLOW, COLOR_BLACK);
	}

	time_prev = get_time_sec();
	proc_list_refresh(&plist);

	while (running) {
		/* Cycle lists: prev becomes temp (to be overwritten), current becomes prev */
		temp_list = prev_plist;
		prev_plist = plist;
		plist = temp_list;

		if (proc_list_refresh(&plist) != 0)
			break;

		time_now = get_time_sec();
		time_delta = time_now - time_prev;
		/* Avoid division by zero or negative time */
		if (time_delta < 0.1)
			time_delta = 0.1;

		/* CPU Usage Calculation */
		for (i = 0; i < plist.count; i++) {
			struct proc_info *curr = &plist.procs[i];
			
			curr->cpu_percent = 0.0;

			/* Find matching PID in previous snapshot */
			for (j = 0; j < prev_plist.count; j++) {
				if (curr->pid == prev_plist.procs[j].pid) {
					unsigned long long delta_ticks =
						(curr->utime + curr->stime) -
						(prev_plist.procs[j].utime + prev_plist.procs[j].stime);

					/* Formula: (ticks / system_ticks_per_sec) / elapsed_seconds * 100% */
					curr->cpu_percent = (float)(
						(100.0 * delta_ticks / clk_tck) / time_delta
					);
					break;
				}
			}
		}
		time_prev = time_now;

		/* Sort and Render */
		proc_list_sort(&plist, sort_mode);
		clear();
		draw_header();

		max_rows = LINES - 2;

		/* Scroll Bounds Check */
		if (scroll_offset > (int)plist.count - max_rows)
			scroll_offset = (int)plist.count - max_rows;
		if (scroll_offset < 0)
			scroll_offset = 0;

		row = 1;
		for (i = 0; i < plist.count; i++) {
			struct proc_info *p = &plist.procs[i];
			char pid_str[32];
			
			snprintf(pid_str, sizeof(pid_str), "%d", p->pid);

			/* Filtering Logic */
			if (kill_mode) {
				/* In kill mode, filter list by PID being typed */
				if (strlen(kill_buffer) > 0) {
					if (strncmp(pid_str, kill_buffer, strlen(kill_buffer)) != 0)
						continue;
				}
			} else {
				/* In normal mode, filter by name or PID */
				if (strlen(filter) > 0) {
					if (!strstr(p->name, filter) && !strstr(pid_str, filter))
						continue;
				}
			}

			/* Scrolling: skip rows before the offset (unless we are filtering) */
			if (!((filter_mode && strlen(filter) > 0) || (kill_mode && strlen(kill_buffer) > 0))) {
				if ((int)i < scroll_offset)
					continue;
			}

			if (row > max_rows)
				break;

			/* Highlight processes consuming significant CPU */
			if (p->cpu_percent > 50.0)
				attron(A_BOLD);

			mvprintw(row++, 0, "%-8d %-8d %-6c %-12ld %-6.1f %s",
				 p->pid, p->ppid, p->state, p->rss, p->cpu_percent, p->name);

			if (p->cpu_percent > 50.0)
				attroff(A_BOLD);
		}

		input_cursor_x = draw_status_bar(sort_mode, filter, kill_mode,
						 kill_buffer, (int)plist.count, current_signal);

		/* Draw Cursor if user is typing */
		if (filter_mode || kill_mode) {
			attron(A_REVERSE | A_BLINK);
			mvaddch(LINES - 1, input_cursor_x, '_');
			attroff(A_REVERSE | A_BLINK);
		}

		refresh();
		ch = getch();

		/* Input Handling State Machine */
		if (filter_mode) {
			if (ch == '\n' || ch == KEY_ENTER) {
				filter_mode = 0;
			} else if (ch == KEY_BACKSPACE || ch == 127) {
				len = strlen(filter);
				if (len > 0)
					filter[len - 1] = '\0';
			} else if (ch == KEY_ESCAPE) {
				filter_mode = 0;
				memset(filter, 0, sizeof(filter));
			} else if (isprint(ch) && strlen(filter) < 63) {
				len = strlen(filter);
				filter[len] = (char)ch;
				filter[len + 1] = '\0';
			}
		} else if (kill_mode) {
			if (ch == '\n' || ch == KEY_ENTER) {
				if (strlen(kill_buffer) > 0) {
					pid_t target = atoi(kill_buffer);
					send_process_signal(target, current_signal);
				}
				kill_mode = 0;
				memset(kill_buffer, 0, sizeof(kill_buffer));
			} else if (ch == KEY_ESCAPE) {
				kill_mode = 0;
				memset(kill_buffer, 0, sizeof(kill_buffer));
			} else if (ch == KEY_BACKSPACE || ch == 127) {
				len = strlen(kill_buffer);
				if (len > 0)
					kill_buffer[len - 1] = '\0';
			} else if (isdigit(ch) && strlen(kill_buffer) < 15) {
				len = strlen(kill_buffer);
				kill_buffer[len] = (char)ch;
				kill_buffer[len + 1] = '\0';
			}
		} else {
			/* Standard Command Mode */
			switch (ch) {
			case 'q':
				running = 0;
				break;
			case 's':
				sort_mode = (sort_mode + 1) % 5;
				break;
			case 'f':
				filter_mode = 1;
				scroll_offset = 0;
				break;
			case 'k':
				kill_mode = 1;
				current_signal = SIGTERM;
				scroll_offset = 0;
				memset(kill_buffer, 0, sizeof(kill_buffer));
				break;
			case 'K':
				kill_mode = 1;
				current_signal = SIGKILL;
				scroll_offset = 0;
				memset(kill_buffer, 0, sizeof(kill_buffer));
				break;
			case KEY_UP:
				if (scroll_offset > 0)
					scroll_offset--;
				break;
			case KEY_DOWN:
				if (scroll_offset < (int)plist.count - 1)
					scroll_offset++;
				break;
			}
		}
	}

	endwin();
	proc_list_free(&plist);
	proc_list_free(&prev_plist);
}
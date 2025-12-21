/**
 * @file tui.c
 * @brief Text-based User Interface (TUI) implementation using ncurses.
 *
 * This module manages the interactive display, user input handling,
 * and rendering of the process list in the terminal.
 */

#include <ncurses.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include "process_info.h"
#include "tui.h"

#define KEY_ESCAPE 27
#define FILTER_INPUT_OFFSET 55

/**
 * @brief Draws the column headers for the process table.
 *
 * Uses bold and reverse video attributes for visibility.
 */
static void draw_header(void)
{
	int x;
	attron(A_BOLD | A_REVERSE);
	mvprintw(0, 0, "%-8s %-10s %-6s %-12s %s",
		 "PID", "PPID", "STATE", "RSS(pages)", "NAME");
	
	/* Fill remainder of the line */
	for (x = getcurx(stdscr); x < COLS; x++)
		addch(' ');
	
	attroff(A_BOLD | A_REVERSE);
}

/**
 * @brief Converts the sort enum to a string for display.
 * @param sort_mode The current sorting mode.
 * @return String representation (e.g., "PID", "MEM").
 */
static const char *get_sort_name(int sort_mode)
{
	switch (sort_mode) {
	case SORT_PID:  return "PID";
	case SORT_PPID: return "PPID";
	case SORT_MEM:  return "MEM";
	case SORT_NAME: return "NAME";
	default:        return "UNKNOWN";
	}
}

/**
 * @brief Draws the bottom status bar with controls and state.
 *
 * @param sort_mode Current sort mode to display.
 * @param filter Current filter string to display.
 */
static void draw_status_bar(int sort_mode, const char *filter)
{
	int row = LINES - 1;
	int x;

	attron(A_REVERSE);
	mvprintw(row, 0, " [q] Quit | [s] Sort | [f] Filter (Name): ");
	mvprintw(row, FILTER_INPUT_OFFSET, "%s", filter);

	for (x = getcurx(stdscr); x < COLS; x++)
		addch(' ');
	attroff(A_REVERSE);

	/* Right-aligned mode indicator */
	mvprintw(row, COLS - 20, "[ Mode: %s ] ", get_sort_name(sort_mode));
}

void start_tui(void)
{
	struct proc_list plist;
	int running = 1;
	int ch;
	int row;
	size_t i;
	int sort_mode = SORT_PID;
	
	/* Filter state */
	char filter[64] = {0};
	int filter_mode = 0; /* 1 if user is typing a filter */
	size_t len;

	if (proc_list_init(&plist) != 0) {
		fprintf(stderr, "Failed to init list\n");
		return;
	}

	/* Ncurses setup */
	initscr();
	cbreak();
	noecho();
	curs_set(0); 
	keypad(stdscr, TRUE);
	timeout(1000); /* Non-blocking wait (1 sec) */

	while (running) {
		if (proc_list_refresh(&plist) != 0)
			break;
		
		proc_list_sort(&plist, sort_mode);

		clear();
		draw_header();

		row = 1;
		for (i = 0; i < plist.count; i++) {
			struct proc_info *p = &plist.procs[i];

			/* Apply filter if active */
			if (strlen(filter) > 0 && !strstr(p->name, filter))
				continue;

			if (row >= LINES - 1) 
				break; 
			
			mvprintw(row++, 0, "%-8d %-10d %-6c %-12ld %s",
				 p->pid, p->ppid, p->state, p->rss, p->name);
		}

		draw_status_bar(sort_mode, filter);
		
		/* Draw input cursor if in filter mode */
		if (filter_mode) {
			attron(A_REVERSE | A_BLINK);
			mvaddch(LINES - 1, FILTER_INPUT_OFFSET + strlen(filter), '_');
			attroff(A_REVERSE | A_BLINK);
		}

		refresh();

		ch = getch();

		/* Input Handling */
		if (filter_mode) {
			if (ch == '\n' || ch == KEY_ENTER) {
				filter_mode = 0;
			} else if (ch == KEY_BACKSPACE || ch == 127) {
				len = strlen(filter);
				if (len > 0) filter[len - 1] = '\0';
			} else if (ch == KEY_ESCAPE) {
				filter_mode = 0;
				memset(filter, 0, sizeof(filter));
			} else if (isprint(ch) && strlen(filter) < 63) {
				len = strlen(filter);
				filter[len] = (char)ch;
				filter[len + 1] = '\0';
			}
		} else {
			switch (ch) {
			case 'q':
				running = 0;
				break;
			case 's':
				sort_mode = (sort_mode + 1) % 4;
				break;
			case 'f':
				filter_mode = 1;
				break;
			}
		}
	}

	endwin();
	proc_list_free(&plist);
}
/**
 * tui.h - Header file for the Text-based User Interface (TUI) module.
 */

#ifndef TUI_H
#define TUI_H

/**
 * start_tui() - Starts the interactive TUI mode.
 *
 * Initializes ncurses, handles the main event loop, refreshes process data,
 * calculates CPU usage, and processes user input (keys).
 *
 * This function does not return until the user exits the application.
 */
void start_tui(void);

#endif /* TUI_H */
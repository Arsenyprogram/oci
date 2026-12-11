#ifndef TERMINAL_H
#define TERMINAL_H

#include <signal.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

static struct termios saved_terminal;
static int terminal_changed;
static volatile sig_atomic_t interrupted;

static void stop_input(int signal_number)
{
    interrupted = signal_number;
}

static int read_keys(int echo)
{
    if (!isatty(STDIN_FILENO))
        return 0;

    struct sigaction action = {0};
    action.sa_handler = stop_input;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGINT, &action, NULL) == -1 ||
        sigaction(SIGTERM, &action, NULL) == -1 ||
        tcgetattr(STDIN_FILENO, &saved_terminal) == -1) {
        perror("terminal");
        return -1;
    }

    /* Без ICANON терминал передаёт клавиши сразу. */
    struct termios mode = saved_terminal;
    mode.c_lflag &= ~ICANON;
    if (!echo)
        mode.c_lflag &= ~ECHO;
    mode.c_cc[VMIN] = 1;
    mode.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &mode) == -1) {
        perror("tcsetattr");
        return -1;
    }
    terminal_changed = 1;
    return 0;
}

static int restore_terminal(void)
{
    if (terminal_changed &&
        tcsetattr(STDIN_FILENO, TCSANOW, &saved_terminal) == -1) {
        perror("tcsetattr");
        return -1;
    }
    return 0;
}
#endif

#pragma once
#include "game.h"

enum { LINE_SIZE = 128, HISTORY = 32, LOG_LINES = 256 };
typedef enum { INFO, COMMAND, ERROR_LINE } Kind;
typedef struct {
    char text[LINE_SIZE];
    Kind kind;
    double seconds;
} Line;

typedef struct {
    bool open, full, focus, scroll, completing;
    char input[LINE_SIZE], history[HISTORY][LINE_SIZE], draft[LINE_SIZE];
    int count, cursor;
    Line lines[LOG_LINES];
    int start, length;
} Console;

void console_log(Console *c, Kind kind, const char *text);
bool console_run(Console *c, Game *g, const char *text);
void console_history(Console *c, int step);
void console_complete(Console *c);

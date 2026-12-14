#include "console.h"
#include <stdio.h>
#include <string.h>

static const char *commands[] = {
    "camera.free", "camera.position", "clear", "debug.grid", "debug.menu",
    "debug.profiler", "help", "menu graphics", "menu title", "newgame", "pause", "quit"
};
enum { COMMAND_COUNT = sizeof(commands) / sizeof(commands[0]) };

void console_log(Console *c, Kind kind, const char *text) {
    if (c->length == LOG_LINES) {
        c->start = (c->start + 1) % LOG_LINES;
        c->length--;
    }
    Line *line = &c->lines[(c->start + c->length++) % LOG_LINES];
    snprintf(line->text, LINE_SIZE, "%s", text);
    line->kind = kind;
    line->seconds = IsWindowReady() ? GetTime() : 0;
    c->scroll = true;
}

static void remember(Console *c, const char *text) {
    if (!c->count || strcmp(text, c->history[c->count - 1])) {
        if (c->count == HISTORY) {
            memmove(c->history, c->history + 1, sizeof(c->history[0]) * (HISTORY - 1));
            c->count--;
        }
        snprintf(c->history[c->count++], LINE_SIZE, "%s", text);
    }
    c->cursor = c->count;
    c->completing = false;
}

void console_history(Console *c, int step) {
    if (c->cursor == c->count) strcpy(c->draft, c->input);
    c->cursor += step;
    if (c->cursor < 0) c->cursor = 0;
    if (c->cursor > c->count) c->cursor = c->count;
    strcpy(c->input, c->cursor == c->count ? c->draft : c->history[c->cursor]);
    c->completing = false;
}

void console_complete(Console *c) {
    size_t length = strlen(c->input);
    const char *first = NULL;
    size_t common = 0;
    int count = 0;
    for (int i = 0; i < COMMAND_COUNT; i++) {
        const char *name = commands[i];
        if (strncmp(c->input, name, length)) continue;
        if (!first) {
            first = name;
            common = strlen(name);
        }
        while (common > length && strncmp(first, name, common)) common--;
        if (c->completing) console_log(c, INFO, name);
        count++;
    }
    if (first) snprintf(c->input, LINE_SIZE, "%.*s", (int)common, first);
    else console_log(c, ERROR_LINE, "No matches");
    c->completing = count > 1;
}

bool console_run(Console *c, Game *g, const char *text) {
    if (!*text) return false;
    remember(c, text);
    console_log(c, COMMAND, text);
    if (!strcmp(text, "help")) {
        for (int i = 0; i < COMMAND_COUNT; i++) console_log(c, INFO, commands[i]);
    } else if (!strcmp(text, "clear")) c->length = c->start = 0;
    else if (!strcmp(text, "quit")) g->quit = true;
    else if (!strcmp(text, "newgame")) game_start(g);
    else if (!strcmp(text, "menu title")) game_title(g);
    else if (!strcmp(text, "menu graphics")) g->graphics = !g->graphics;
    else if (!strcmp(text, "debug.profiler")) g->profiler = !g->profiler;
    else if (!strcmp(text, "debug.grid")) g->grid = !g->grid;
    else if (!strcmp(text, "debug.menu")) g->debug = !g->debug;
    else if (!strcmp(text, "camera.position") && g->page != TITLE) {
        Vector3 p = game_camera(g).position;
        char message[LINE_SIZE];
        snprintf(message, sizeof(message), "Eye  %.2f  %.2f  %.2f", p.x, p.y, p.z);
        console_log(c, INFO, message);
    } else if (!strcmp(text, "camera.free") && g->page == PLAY) game_free_camera(g);
    else if (!strcmp(text, "pause") && g->page != TITLE) g->page = g->page == PLAY ? PAUSE : PLAY;
    else {
        console_log(c, ERROR_LINE, "Unknown or unavailable command. Type help for the list.");
        return false;
    }
    return true;
}

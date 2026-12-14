#pragma once
#include "game.h"

void scene_draw(const Game *g);
void menu_init(void);
void menu_draw(Game *g, bool interactive);
void menu_shutdown(void);

// Screen art uses a 1280 x 720 safe area, centered at (640, 360).
extern Font ui_body, ui_display;
#define UI_INK   ((Color){43,25,49,255})
#define UI_GOLD  ((Color){255,201,75,255})
#define UI_CREAM ((Color){255,248,212,255})
#define UI_WINE  ((Color){140,33,55,255})

void ui_label(Font font, const char *text, float x, float y, float size, Color color);
void ui_page(Rectangle page);
void ui_diamond(float x, float y, float radius, Color tint);
void ui_crown(float x, float y, float scale, float angle);
void hud_draw(const Game *g, float left, float top);

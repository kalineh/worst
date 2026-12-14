#pragma once
#include "game.h"

void scene_draw(const Game *g);
void menu_init(void);
void menu_draw(Game *g, bool interactive);
void menu_shutdown(void);

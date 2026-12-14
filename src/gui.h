#pragma once
#include "console.h"

typedef struct {
    float frame[180];
    int next;
    float update_ms, scene_ms, ui_ms;
} Profile;

void gui_init(void);
void gui_draw(Game *g, Console *c, const Profile *profile);
void gui_shutdown(void);

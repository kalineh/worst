#pragma once
#include <stdbool.h>
#include "raylib.h"
#include "box3d/id.h"

typedef enum { TITLE, PLAY, PAUSE } Page;
typedef struct {
    Page page;
    bool graphics, debug, profiler, grid, quit;
    bool free_camera, jump;
    float yaw, pitch, time, accumulator;
    Vector3 eye, player;
    b3WorldId world;
    b3BodyId body;
    int fov, fps;
    bool vsync, borderless;
} Game;

typedef struct {
    float right, forward, rise;
    Vector2 look;
    bool jump, fast;
} Input;

enum { FLOOR_SIZE = 8 };

void game_title(Game *g);
void game_start(Game *g);
void game_escape(Game *g);
void game_free_camera(Game *g);
void game_update(Game *g, Input input, float dt);
Camera3D game_camera(const Game *g);

#pragma once
#include "kingdom.h"
#include "box3d/id.h"

typedef enum { TITLE, PLAY, PAUSE } Page;
typedef enum { NONE, TALK, TUTORIAL, REVIEW, BOOK, REWARD, ENDING } Modal;
typedef enum { SILENT, PICK, CRUNCH, COIN, TRIUMPH, SPLASH, BUMP, HOP, GROWL, PAGE, SPILL } Cue;
enum { GOAL = 2000, MAX_FRUIT = 240, CART_CAP = 80 };
typedef struct {
    Vector3 pos, velocity;
    float roll;
} Apple;

typedef struct {
    float right, forward, rise;
    Vector2 look;
    bool jump, fast, tap, use, held, eat, journal, load, hitch, travel;
    int choice;
} Input;

typedef struct {
    Page page;
    bool graphics, debug, profiler, grid, quit, free_camera;
    int fov, fps;
    bool has_manual;
    char manual_name[64];
    bool muted, vsync, borderless, demo, has_save, confirm_restart, confirm_load, naming;
    char save_name[64];
    const char *save_dir;
    float autosave;
    bool dirty;
    b3WorldId world;
    b3BodyId bodies[MAX_FRUIT];
    Vector3 eye;
    float yaw, pitch, accumulator, orbit;
    bool jump;
    Cue cue;

    Modal modal;
    int book_page;
    const char *speaker, *heading_text, *message;
    char prompt[128], notice[160], copy[512];
    float hold, notice_time, demon_time;
    bool repeat;
    int shaking_tree;
    float shake;
    int flight;

    // Pointer-free state below this line is the versioned autosave payload.
    Vector3 player, safe, velocity;
    float time, heading, stride, sprint, recovery, bend, breath, backwards;
    bool grounded;
    int deaths, eaten, bag, tribute, cargo, shakes;
    bool pack, compass, glove, swim, royal, gold, cart, pulling;
    bool tutorial, met_farmer, escort, relic, shoes, won;
    float visit, harvest, ramble, rest;
    int greg_step, greg_line, chatter;
    Vector3 wagon, greg, drift;
    float wheel, wagon_yaw, tilt, greg_yaw;
    int count;
    Apple fruit[MAX_FRUIT];
} Game;

void game_title(Game *g);
void game_start(Game *g);
void game_manual_continue(Game *g);
void game_continue(Game *g);
void game_escape(Game *g);
void game_free_camera(Game *g);
void game_update(Game *g, Input input, float dt);
Camera3D game_camera(const Game *g);
const char *objective(const Game *g);
Vector3 destination(const Game *g);
void manual_save(Game *g);
const char *save_rule(const Game *g);
void save_setup(Game *g, const char *dir);
void save_update(Game *g, float dt);
void game_save(Game *g);

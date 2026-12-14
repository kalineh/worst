#pragma once
#include "kingdom.h"
#include "cast.h"
#include "box3d/id.h"

// Stored as a byte in saves. Keep the original stages in order.
enum { BRIDGE_CLOSED, LETTER_WAITING, LETTER_HELD, BRIDGE_OPEN, LETTER_DOWN };
typedef enum { TITLE, PLAY, PAUSE } Page;
typedef enum { NONE, TALK, TUTORIAL, REVIEW, BOOK, SHOP, REWARD, ENDING } Modal;
typedef enum { REVIEW_ROW, REVIEW_COLUMN, REVIEW_WAIT, REVIEW_COUNT } ReviewMode;
typedef enum { SILENT, PICK, CRUNCH, COIN, TRIUMPH, SPLASH, BUMP, HOP, GROWL, PAGE, PANT, SPILL } Cue;
typedef enum { BACKPACK, SHOES, GRIP, LICENCE, REVERSE_SHOES, STOCK_COUNT } Upgrade;
typedef struct {
    const char *name;
    int price;
    enum Prize prize;
    const char *effect;
} Product;
extern const Product stock[STOCK_COUNT];

enum { COIN_SPOTS = 12, GOAL = 2000, LESSON_COUNT = 27, MAX_FRUIT = 240, CART_CAP = 80 };
typedef struct {
    Vector3 pos, velocity;
    float roll;
} Apple;

typedef struct {
    float right, forward, rise;
    Vector2 look;
    bool loading;
    bool jump, fast, tap, use, held, journal, load, hitch, travel;
    int choice, vertical;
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
    Vector3 eye, step_delta;
    float yaw_step, camera_length;
    float effort, rest_progress, stamina_delay, greg_warning;
    float yaw, pitch, accumulator, orbit;
    bool jump;
    Cue cue;

    Modal modal;
    int book_page;
    int shop_item, coin_slot;
    float coin_flight, coin_flash;
    bool buying, first_offering;
    const char *speaker, *heading_text, *message;
    char prompt[128], notice[160], copy[512];
    float hold, notice_time, notice_age, demon_time;
    float panel_open, backdrop;
    bool closing, release_e;
    ReviewMode review_mode;
    bool yes_second, selected_second, repeat_yes;
    int repetitions, repeats_left;
    float reflection;
    int shaking_tree;
    float shake;
    int flight;
    float required_hold, dialogue_time, return_time, bubble_time, drowning;
    bool focus, grant;
    float reject, offer, still, lesson_delay;
    int miss_side;
    float pickup, letter_motion, eating, snack_turn;
    int picked;
    bool announcing;
    int lesson_id;
    unsigned pending_lessons;
    char lesson_name[40];
    int rejected;
    Vector3 framed;
    Vector3 subject;
    Camera3D closeup;
    const char *bubble;
    enum Prize prize;
    float ceremony;

    // Pointer-free state below this line is the versioned autosave payload.
    Vector3 player, safe, velocity;
    float time, heading, stride, sprint, recovery, bend, breath, backwards;
    bool grounded;
    int deaths, eaten, bag, tribute, cargo, shakes;
    bool pack, compass, glove, swim, royal, gold, cart, pulling;
    bool tutorial, met_farmer, escort, relic, shoes, won;
    unsigned char bridge_stage;
    bool decree;
    float visit, harvest, ramble, rest;
    int greg_step, greg_line, chatter;
    Vector3 wagon, greg, drift;
    float wheel, wagon_yaw, tilt, greg_yaw;
    int count;
    Apple fruit[MAX_FRUIT];
    unsigned lesson_mask;
    int fallen_gold; // One-based index in fruit, zero when the relic is elsewhere.
    bool grip, licence, reverse_shoes;
    int coins, coin_piles[COIN_SPOTS];
    Vector3 letter_pos;
    float letter_yaw;
} Game;

static inline unsigned world_access(const Game *g) {
    return (g->royal ? OPEN_ORCHARD : 0) | (g->bridge_stage==BRIDGE_OPEN ? OPEN_BRIDGE : 0);
}

bool owns_upgrade(const Game *g, Upgrade item);
Vector3 coin_spot(int slot);
const char *lesson_title(int id);
const char *lesson_text(int id);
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
void manual_confirm(Game *g);
const char *save_rule(const Game *g);
void save_setup(Game *g, const char *dir);
void save_update(Game *g, float dt);
void game_save(Game *g);

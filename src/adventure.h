#pragma once
#include "game.h"
#include "raymath.h"

static inline Vector3 facing(float yaw) { return (Vector3){sinf(yaw),0,-cosf(yaw)}; }
static inline bool near_point(Vector3 a, Vector3 b, float range) {
    return Vector3DistanceSqr(a,b) <= range*range;
}

float letter_progress(const Game *g);
Vector3 render_player(const Game *g);
void focus_on(Game *g, Vector3 subject);
float focus_amount(const Game *g);
void apple_toss(Game *g);
void notify(Game *g, Cue sound, const char *format, ...);
void apples_init(Game *g, bool restore);
void apples_step(Game *g, float dt);
void apple_drop(Game *g, Vector3 p, Vector3 velocity);
void apple_remove(Game *g, int index);
void cart_step(Game *g, float dt, float turn);
void cart_input(Game *g, Input input);
bool buy_upgrade(Game *g, Upgrade item);
void pay_tribute_coin(Game *g);
void coins_step(Game *g, float dt);
void lesson_queue(Game *g,int id);
Vector3 offer_impact(const Game *g);
void quest_input(Game *g, Input input);
void quest_step(Game *g, float dt);
void quest_prompt(Game *g);
void modal_input(Game *g, Input input, float dt);
void tutorial_open(Game *g);
void save_input(Game *g);

#pragma once
#include "raylib.h"

typedef enum { GREG, FARMER, KING, TEACHER, WARDEN, CRIER, MERCHANT } Actor;
enum Prize { PACK_PRIZE, SHOES_PRIZE, COMPASS_PRIZE, SWIM_PRIZE, PERMIT_PRIZE, GLOVE_PRIZE, APPLE_PRIZE, CART_PRIZE };

typedef struct {
    Vector3 center;
    float yaw, tilt, grip, strain;
} LetterPose;
void draw_letter(LetterPose letter);

// The apple reaches the mouth three times during the five-second meal.
static inline float bite_time(int i) { return .32f+.2f*i; }

// Positions at ground contact, yaw in radians from -Z toward +X.
// Stride and airborne are horizontal and vertical speed in m/s. Bend goes from 0 to 1.
// Reject goes from 0 to 1 over 1.85 seconds on a failed pickup, otherwise 0.
// Rest goes from 0 to 1 over three breaths after exhausting stamina.
// Offer goes from 0 to 1 over .82 seconds, with release at .45.
void draw_hero(Vector3 feet, float yaw, float time, float stride, float airborne, float bend,
               bool pack, bool glove, bool gold, bool pulling, float reject, float offer, float rest, float eating,
               const LetterPose *letter);
void draw_npc(Actor actor, Vector3 feet, float yaw, float time, bool walking, bool talking);
void draw_demon(Vector3 center, float yaw, float time, float scale);
void draw_coin(Vector3 center, float angle);
void draw_apple(Vector3 center, float roll, bool gold);
void draw_glove(Vector3 center, float time);
void draw_prize(enum Prize prize, Vector3 center, float time);
void draw_cart(Vector3 feet, float yaw, float wheel, float tilt, int apples);

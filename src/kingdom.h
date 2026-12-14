#pragma once
#include <stdbool.h>
#include "raylib.h"

typedef enum {
    ALTAR, WELL, FARM, COTTAGE, ORCHARD, SWIM, SUMMIT, RUINS, CASTLE, ROYAL,
    KEEPER, MILL, DECREE, STALL, LANDMARK_COUNT
} Landmark;

enum { OPEN_ORCHARD=1, OPEN_BRIDGE=2 };

enum {
    WEST = -49, EAST = 49, NORTH = -64, SOUTH = 39,
    RIVER_NORTH = -35, RIVER_SOUTH = -29,
    ROYAL_TREE = 8 // First tree inside the garden.
};

Vector3 landmark(Landmark id);
float ground_y(float x, float z);
bool in_water(float x, float z);
bool blocked(float x, float z, float feet_y, float radius, unsigned access);
float camera_pitch_limit(Vector3 target, Vector3 forward, float reach);
bool camera_blocked(Vector3 eye, unsigned access);
int tree_count(void);
Vector3 tree_pos(int i);
int greg_count(void);
Vector3 greg_point(int i);

void kingdom_init(void);
void draw_kingdom(Camera3D camera, float time, unsigned access, int shaking_tree, float shake);
void kingdom_close(void);

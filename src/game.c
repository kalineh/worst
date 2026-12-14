#include "game.h"
#include "box3d/box3d.h"
#include "raymath.h"

void game_title(Game *g) {
    if (B3_IS_NON_NULL(g->world)) b3DestroyWorld(g->world);
    g->world = (b3WorldId){0};
    g->body = (b3BodyId){0};
    g->page = TITLE;
    g->debug = g->graphics = g->free_camera = false;
}

static b3BodyId box(Game *g, bool movable, float y, float half_width, float half_height) {
    b3BodyDef def = b3DefaultBodyDef();
    def.position.y = y;
    if (movable) {
        def.type = b3_dynamicBody;
        def.motionLocks.angularX = def.motionLocks.angularY = def.motionLocks.angularZ = true;
    }
    b3BodyId id = b3CreateBody(g->world, &def);
    b3BoxHull hull = b3MakeBoxHull(half_width, half_height, half_width);
    b3ShapeDef shape = b3DefaultShapeDef();
    b3CreateHullShape(id, &shape, &hull.base);
    return id;
}

void game_start(Game *g) {
    game_title(g);
    g->page = PLAY;
    g->time = g->accumulator = g->yaw = 0;
    g->jump = false;
    g->pitch = -.35f;
    b3WorldDef def = b3DefaultWorldDef();
    def.gravity = (b3Vec3){0, -20, 0};
    g->world = b3CreateWorld(&def);
    box(g, false, -.5f, FLOOR_SIZE * .5f, .5f);
    g->player = (Vector3){0, .76f, 0};
    g->body = box(g, true, g->player.y, .5f, .75f);
}

void game_escape(Game *g) {
    if (g->debug) g->debug = false;
    else if (g->graphics) g->graphics = false;
    else if (g->page == PLAY) g->page = PAUSE;
    else if (g->page == PAUSE) g->page = PLAY;
}

static Vector3 direction(const Game *g) {
    float flat = cosf(g->pitch);
    return (Vector3){sinf(g->yaw)*flat, sinf(g->pitch), -cosf(g->yaw)*flat};
}

Camera3D game_camera(const Game *g) {
    Camera3D camera = {.up = {0,1,0}, .fovy = g->fov, .projection = CAMERA_PERSPECTIVE};
    if (g->free_camera) {
        camera.position = g->eye;
        camera.target = Vector3Add(g->eye, direction(g));
    } else {
        camera.target = g->player;
        camera.position = Vector3Subtract(camera.target, Vector3Scale(direction(g), 6));
    }
    return camera;
}

void game_free_camera(Game *g) {
    if (g->page != PLAY) return;
    if (!g->free_camera) g->eye = game_camera(g).position;
    else g->pitch = Clamp(g->pitch, -1.3f, -.08f);
    g->free_camera = !g->free_camera;
    g->jump = false;
}

static bool grounded(b3BodyId body) {
    b3ContactData contacts[8];
    int count = b3Body_GetContactData(body, contacts, 8);
    for (int i = 0; i < count; i++) {
        b3ContactData c = contacts[i];
        b3BodyId a = b3Shape_GetBody(c.shapeIdA);
        float sign = B3_ID_EQUALS(a, body) ? -1 : 1;
        for (int j = 0; j < c.manifoldCount; j++) {
            if (c.manifolds[j].pointCount && c.manifolds[j].normal.y * sign > .6f) return true;
        }
    }
    return false;
}

void game_update(Game *g, Input input, float dt) {
    if (g->page != PLAY || g->graphics || g->debug) return;
    dt = Clamp(dt, 0, .1f);
    g->yaw += input.look.x * .0025f;
    float pitch = g->pitch - input.look.y * .0025f;
    g->pitch = g->free_camera ? Clamp(pitch, -1.55f, 1.55f) : Clamp(pitch, -1.3f, -.08f);
    float x = sinf(g->yaw), z = cosf(g->yaw);
    Vector3 right = {z, 0, x};
    Vector3 forward = g->free_camera ? direction(g) : (Vector3){x, 0, -z};
    Vector3 move = Vector3Add(Vector3Scale(right, input.right), Vector3Scale(forward, input.forward));
    if (g->free_camera) {
        move.y += input.rise;
        g->eye = Vector3Add(g->eye, Vector3Scale(Vector3Normalize(move), dt * (input.fast ? 24 : 6)));
        return;
    }

    g->jump |= input.jump; // Keep the edge across frames shorter than one simulation tick.
    g->accumulator += dt;
    const float tick = 1.f / 60;
    move = Vector3Scale(Vector3Normalize(move), 4);
    while (g->accumulator >= tick) {
        float vy = b3Body_GetLinearVelocity(g->body).y;
        if (g->jump && vy <= .1f && grounded(g->body)) vy = 8;
        g->jump = false;
        b3Body_SetLinearVelocity(g->body, (b3Vec3){move.x, vy, move.z});
        b3World_Step(g->world, tick, 4);
        g->time += tick;
        g->accumulator -= tick;
        b3Pos p = b3Body_GetPosition(g->body);
        g->player = (Vector3){p.x, p.y, p.z};
        if (p.y < -8) {
            game_start(g);
            return;
        }
    }
}

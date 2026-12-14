#include "view.h"
#include "raymath.h"
#include "rlgl.h"

// Give the placeholder geometry three flat values, even with the default shader.
static void block(float x, float y, float z, float w, float h, float d, Color color) {
    DrawCube((Vector3){x,y,z}, w,h,d, ColorBrightness(color, -.23f));
    DrawCube((Vector3){x,y,z+d*.5f}, w,h,.001f, color);
    DrawCube((Vector3){x,y+h*.5f,z}, w,.001f,d, ColorBrightness(color, .3f));
}

static void pawn(Vector3 at) {
    const Color ink = {44,32,54,255}, gold = {255,188,26,255};
    rlPushMatrix();
    rlTranslatef(at.x, at.y, at.z);
    for (int side = -1; side <= 1; side += 2) {
        block(side*.29f, -.48f, 0, .10f,.35f,.12f, ink);
        block(side*.29f, -.655f, .07f, .27f,.19f,.43f, ink);
        block(side*.55f, -.22f, .02f, .085f,.38f,.10f, ink);
        block(side*.55f, -.44f, .02f, .16f,.16f,.20f, ink);
    }
    block(0,.16f,0, 1,1,1, gold);
    for (int side = -1; side <= 1; side += 2) {
        block(side*.244f,.13f,.505f, .083f,.156f,.015f, ink);
        block(side*.326f,.025f,.505f, .137f,.053f,.015f, (Color){255,123,47,255});
        rlPushMatrix();
        rlTranslatef(side*.25f,.295f,.505f);
        rlRotatef(-side*17,0,0,1);
        block(0,0,0, .169f,.04f,.015f, ink);
        rlPopMatrix();
    }
    block(0,-.032f,.505f, .238f,.041f,.018f, ink);
    rlPopMatrix();
}

static void island(int size) {
    float edge = size * .5f;
    block(0,-.60f,0, size-.06f,.76f,size-.06f, (Color){164,85,56,255});
    block(0,-1.09f,0, size-.46f,.26f,size-.46f, (Color){124,65,63,255});
    block(0,-1.3f,0, size-1.25f,.20f,size-1.25f, (Color){93,60,73,255});
    for (int x = 0; x < size; x++) {
        for (int z = 0; z < size; z++) {
            float cx = x-edge+.5f, cz = z-edge+.5f;
            Color grass = (x+z)%2 ? (Color){100,186,47,255} : (Color){121,199,52,255};
            block(cx,-.15f,cz, 1,.3f,1, grass);
            if (z == size-1) {
                block(cx+.11f,-.36f,edge-.015f,.36f,.14f,.03f,grass);
                block(cx-.19f,-.6f,edge-.024f,.22f,.14f,.03f,(Color){193,108,61,255});
                block(cx+.26f,-.79f,edge-.024f,.28f,.14f,.03f,(Color){134,65,54,255});
            }
        }
    }
}

static void flower(float x, float z, Color petals) {
    block(x,.13f,z, .044f,.26f,.044f, (Color){53,148,64,255});
    block(x,.32f,z, .27f,.10f,.08f, petals);
    block(x,.32f,z, .10f,.27f,.08f, petals);
    block(x,.32f,z+.046f, .10f,.10f,.06f, (Color){255,167,22,255});
}

static void sky(int w, int h) {
    DrawRectangleGradientV(0,0,w,h,(Color){51,157,247,255},(Color){202,252,247,255});
    // Distant silhouettes stay in screen space until there's a real level.
    for (int i = 0; i < 2; i++) {
        Color tint = i ? (Color){85,186,196,255} : (Color){122,208,222,255};
        for (int j = 0; j < 13; j++) {
            int y = h*(.68f + i*.17f + .12f*sinf(j*2.42f+i));
            int x = j*w/12;
            DrawCircle(x,y,w/17,tint);
            DrawRectangle(x-w/17,y,2*w/17,h-y,tint);
        }
    }
    const float clouds[][3] = {{.02f,.35f,.066f},{.51f,.26f,.044f},{.91f,.16f,.07f},
                               {.58f,.57f,.027f},{.99f,.48f,.039f},{.61f,.11f,.024f}};
    for (int i = 0; i < 6; i++) {
        float x = clouds[i][0]*w, y = clouds[i][1]*h, r = clouds[i][2]*h;
        Color tint = {240,252,255,255};
        DrawRectangle(x-2*r,y-r*.5f,4*r,r,tint);
        DrawCircle(x-r*2,y,r*.50f,tint);
        DrawCircle(x-r,y-r*.38f,r*.84f,tint);
        DrawCircle(x+r*.24f,y-r*.65f,r*1.14f,tint);
        DrawCircle(x+r*1.5f,y-r*.34f,r*.82f,tint);
        DrawCircle(x+r*2.27f,y,r*.5f,tint);
    }
}

void scene_draw(const Game *g) {
    int w = GetScreenWidth(), h = GetScreenHeight();
    sky(w,h);
    bool title = g->page == TITLE;
    Camera3D camera;
    if (title) {
        camera = (Camera3D){{2.8f,2.4f,5.5f},{0,.36f,0},{0,1,0},34,CAMERA_PERSPECTIVE};
        float scale = fminf(w/1280.f, h/720.f);
        camera.fovy = 2 * RAD2DEG * atanf(tanf(17*DEG2RAD) * h / (720*scale));
        Vector3 right = Vector3Normalize(Vector3CrossProduct(Vector3Subtract(camera.target,camera.position), camera.up));
        Vector3 offset = Vector3Scale(right,-1.61f);
        camera.target = Vector3Add(camera.target, offset);
        camera.position = Vector3Add(camera.position, offset);
    } else camera = game_camera(g);

    BeginMode3D(camera);
    island(title ? 3 : FLOOR_SIZE);
    Vector3 pos = title ? (Vector3){0,.75f,0} : g->player;
    if (title) {
        flower(-1,.12f, WHITE);
        flower(1.08f,-.57f, (Color){255,113,153,255});
        flower(.9f,-.23f, WHITE);
    }
    float edge = (title ? 3 : FLOOR_SIZE)*.5f;
    if (fabsf(pos.x)<edge && fabsf(pos.z)<edge)
        DrawCylinder((Vector3){pos.x,.002f,pos.z}, .62f,.62f,.002f,16,(Color){34,87,58,120});
    pawn(pos);
    if (g->grid && !title) {
        rlPushMatrix();
        rlTranslatef(0,.008f,0);
        DrawGrid(20,1);
        rlPopMatrix();
    }
    EndMode3D();
}

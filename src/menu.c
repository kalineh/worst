#include <stddef.h>
#include "view.h"
#include "raymath.h"
#include "rlgl.h"

static Font display;
static const Color ink = {34,33,65,255}, cream = {255,252,229,255}, yellow = {255,213,53,255};

void menu_init(void) {
    display = LoadFontEx("assets/ui/LuckiestGuy-Regular.ttf", 180, NULL, 0);
    GenTextureMipmaps(&display.texture);
    SetTextureFilter(display.texture, TEXTURE_FILTER_BILINEAR);
}

void menu_shutdown(void) {
    UnloadFont(display);
}

static void label(Font font, const char *text, float x, float y, float size, Color color) {
    Vector2 dim = MeasureTextEx(font, text, size, 1);
    DrawTextEx(font, text, (Vector2){x-dim.x/2,y-dim.y/2}, size, 1, color);
}

static void headline(const char *text, float x, float y, float size, Color color) {
    for (int j = 0; j < 16; j++) {
        float a = j*PI/8;
        label(display, text, x+6*cosf(a), y+6*sinf(a)+6, size, ink);
        label(display, text, x+6*cosf(a), y+6*sinf(a), size, ink);
    }
    label(display, text, x, y, size, color);
}

static void title(void) {
    rlPushMatrix();
    rlTranslatef(350,231,0);
    rlRotatef(-3,0,0,1);
    headline("THE WORST",0,-125,105,cream);
    headline("GAME",0,-4,177,yellow);
    headline("IN THE WORLD",0,103,83,cream);
    rlTranslatef(0,-17,0);
    rlRotatef(-9,0,0,1);
    DrawRectangle(-158,-46,316,98,ink);
    DrawRectangle(-154,-43,308,87,(Color){233,48,61,255});
    DrawRectangleLinesEx((Rectangle){-148,-37,296,75},3,cream);
    label(display,"DEMO",0,13,81,cream);
    rlPopMatrix();
}

static bool button(Vector2 mouse, float x, float y, const char *text, bool enabled) {
    Rectangle r = {x-155,y-28,310,56};
    bool hover = enabled && CheckCollisionPointRec(mouse,r);
    if (hover) {
        r.y -= 3;
        y -= 3;
    }
    DrawRectangleRounded((Rectangle){r.x-4,r.y-4,r.width+8,r.height+14}, .34f, 8, ink);
    Color bg = enabled ? (hover ? yellow : cream) : (Color){171,178,188,255};
    DrawRectangleRounded(r,.26f,8,bg);
    Color fg = enabled ? ink : (Color){100,105,128,255};
    label(display, text, x, y+5, 34, fg);
    if (!enabled) {
        DrawRing((Vector2){x-61,y-5}, 4,7,180,360,16,fg);
        DrawRectangleRounded((Rectangle){x-70,y-5,18,15},.25f,6,fg);
    }
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void graphics(Game *g, Vector2 mouse) {
    headline("GRAPHICS",640,135,78,cream);
    if (button(mouse,640,241,g->borderless ? "BORDERLESS" : "WINDOWED",true))
        g->borderless = !g->borderless;
    if (button(mouse,640,320,g->vsync ? "V-SYNC ON" : "V-SYNC OFF",true)) g->vsync = !g->vsync;
    if (button(mouse,640,399,g->fps ? TextFormat("%d FPS",g->fps) : "UNLIMITED",true))
        g->fps = g->fps == 60 ? 120 : g->fps == 120 ? 0 : 60;
    if (button(mouse,640,478,TextFormat("FOV   %d",g->fov),true)) g->fov = g->fov >= 90 ? 50 : g->fov+10;
    if (button(mouse,640,585,"BACK",true)) g->graphics = false;
}

void menu_draw(Game *g, bool interactive) {
    if (g->page == PLAY && !g->graphics) return;
    float w = GetScreenWidth(), h = GetScreenHeight();
    float scale = fminf(w/1280,h/720);
    float x = (w-1280*scale)*.5f, y = (h-720*scale)*.5f;
    Vector2 mouse = {-1,-1};
    if (interactive) mouse = (Vector2){(GetMouseX()-x)/scale,(GetMouseY()-y)/scale};
    if (g->graphics || g->page == PAUSE) DrawRectangle(0,0,w,h,(Color){17,17,44,153});
    rlPushMatrix();
    rlTranslatef(x,y,0);
    rlScalef(scale,scale,1);
    if (g->graphics) graphics(g,mouse);
    else if (g->page == TITLE) {
        title();
        button(mouse,350,437,"PLAY",false);
        if (button(mouse,350,517,"GRAPHICS",true)) g->graphics = true;
        if (button(mouse,350,597,"QUIT",true)) g->quit = true;
    } else {
        headline("PAUSED",640,170,85,cream);
        if (button(mouse,640,275,"RESUME",true)) g->page = PLAY;
        if (button(mouse,640,354,"NEW GAME",true)) game_start(g);
        if (button(mouse,640,433,"GRAPHICS",true)) g->graphics = true;
        if (button(mouse,640,512,"TITLE SCREEN",true)) game_title(g);
    }
    rlPopMatrix();
}

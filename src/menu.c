#include "view.h"
#include "raymath.h"
#include "rlgl.h"
#include <stddef.h>
#include <string.h>

Font ui_body, ui_display;
static const Color bronze = {173,84,35,255}, ruby = {221,46,62,255};

static Font artwork(const char *file, int size) {
    Font font = LoadFontEx(file,size,NULL,0);
    GenTextureMipmaps(&font.texture);
    SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
    return font;
}

void menu_init(void) {
    ui_display = artwork("assets/ui/LuckiestGuy-Regular.ttf",240);
    ui_body = artwork("assets/ui/Barlow-SemiBold.ttf",54);
}

void menu_shutdown(void) {
    UnloadFont(ui_display);
    UnloadFont(ui_body);
}

void ui_label(Font font, const char *text, float x, float y, float size, Color color) {
    float width = MeasureTextEx(font,text,size,1).x;
    float offset = font.texture.id == ui_display.texture.id ? .39f : .51f;
    DrawTextEx(font,text,(Vector2){x-width/2,y-offset*size},size,1,color);
}

void ui_diamond(float x, float y, float radius, Color tint) {
    DrawPoly((Vector2){x,y},4,radius,0,tint);
}

void ui_crown(float x, float y, float scale, float angle) {
    rlPushMatrix();
    rlTranslatef(x,y,0);
    rlRotatef(angle,0,0,1);
    rlScalef(scale,scale,1);
    const Vector2 points[] = {
        {-38,-20},{-30,22}, {-16,-5},{-14,22}, {0,-31},{0,22},
        {16,-5},{14,22}, {38,-20},{30,22}
    };
    DrawTriangleStrip(points,10,UI_INK);
    rlScalef(.87f,.81f,1);
    DrawTriangleStrip(points,10,UI_GOLD);
    DrawRectangleGradientV(-31,4,62,12,UI_GOLD,bronze);
    for (int i = -1; i <= 1; i++) {
        int px = 42*i, py = i ? -26 : -38;
        DrawCircle(px,py,9,UI_INK);
        DrawCircle(px,py,5,UI_GOLD);
        DrawCircle(px-1,py-2,2,UI_CREAM);
    }
    DrawRectangle(-31,11,62,6,UI_GOLD);
    ui_diamond(0,2,13,UI_CREAM);
    ui_diamond(0,2,10,UI_WINE);
    ui_diamond(0,0,7,ruby);
    ui_diamond(-2,-2,3,UI_CREAM);
    rlPopMatrix();
}

void ui_page(Rectangle r) {
    Rectangle border = {r.x-8,r.y-8,r.width+16,r.height+16};
    DrawRectangleRounded((Rectangle){border.x,border.y+7,border.width,border.height},.08f,6,UI_INK);
    DrawRectangleRounded(border,.08f,6,UI_INK);
    DrawRectangleRounded((Rectangle){r.x-4,r.y-4,r.width+8,r.height+8},.06f,6,UI_GOLD);
    DrawRectangleGradientEx(r,UI_CREAM,(Color){246,211,145,255},(Color){249,223,165,255},UI_CREAM);
    DrawRectangleLinesEx((Rectangle){r.x+8,r.y+8,r.width-16,r.height-16},2,Fade(bronze,.6f));
    for (int i = 0; i < 4; i++) {
        float x = r.x+(i%2 ? r.width-9 : 9);
        float y = r.y+(i/2 ? r.height-9 : 9);
        ui_diamond(x,y,8,bronze);
        ui_diamond(x,y,5,UI_GOLD);
    }
}

static void headline(const char *text, float x, float y, float size, Color color) {
    float depth = size*.055f;
    for (int i = 0; i < 20; ++i) {
        float a = i*PI/10, dx = cosf(a)*(3+depth*.64f), dy = sinf(a)*(3+depth*.64f);
        ui_label(ui_display,text,x+dx,y+dy+depth,size,UI_INK);
        ui_label(ui_display,text,x+dx,y+dy,size,UI_INK);
    }
    ui_label(ui_display,text,x,y+depth,size,bronze);
    ui_label(ui_display,text,x,y-depth*.35f,size,WHITE);
    ui_label(ui_display,text,x,y,size,color);
}

static void sparkle(float x, float y, float r) {
    for (int i = 0; i < 2; i++) {
        Color c = i ? UI_CREAM : UI_INK;
        DrawPoly((Vector2){x,y},4,r,0,c);
        DrawTriangle((Vector2){x,y-2*r},(Vector2){x-r*.5f,y},(Vector2){x+r*.5f,y},c);
        DrawTriangle((Vector2){x,y+2*r},(Vector2){x+r*.5f,y},(Vector2){x-r*.5f,y},c);
        r *= .63f;
    }
}

static void title(bool compact) {
    rlPushMatrix();
    rlTranslatef(340,compact ? 182 : 189,0);
    if (compact) rlScalef(.94f,.94f,1);
    rlRotatef(-3,0,0,1);
    headline("THE WORST",0,-89,96,UI_CREAM);
    headline("GAME",0,24,180,UI_GOLD);
    ui_crown(-207,-143,1.14f,-14);
    sparkle(-247,-9,12);
    sparkle(251,-52,15);
    sparkle(275,-26,7);

    // Folded tails and gold piping on the lower banner.
    for (int side = -1; side <= 1; side += 2) {
        rlPushMatrix();
        rlTranslatef(side*259,146,0);
        rlScalef(side,side,1);
        for (int i = 0; i < 2; i++) {
            float w = 33-i*9, h = 30-i*4;
            Vector2 top = {-48,-h}, base = {-48,h}, notch = {9-i*6,0};
            Color color = i ? UI_WINE : UI_INK;
            DrawTriangle(top,base,notch,color);
            DrawTriangle(notch,(Vector2){w,-h},top,color);
            DrawTriangle(notch,base,(Vector2){w,h},color);
        }
        rlPopMatrix();
    }
    DrawRectangle(-234,91,468,78,UI_INK);
    DrawRectangle(-229,96,458,65,UI_GOLD);
    DrawRectangleGradientV(-226,99,452,59,ruby,UI_WINE);
    ui_diamond(-203,129,8,UI_GOLD);
    ui_diamond(203,129,8,UI_GOLD);
    ui_label(ui_display,"IN THE WORLD",0,131,54,UI_INK);
    ui_label(ui_display,"IN THE WORLD",0,128,54,UI_CREAM);
    rlPopMatrix();
}

static void demo_stamp(void) {
    rlPushMatrix();
    rlTranslatef(340,209,0);
    rlRotatef(-12,0,0,1);
    DrawRectangle(-158,-46,316,98,UI_INK);
    DrawRectangle(-154,-43,308,87,ruby);
    DrawRectangleLinesEx((Rectangle){-148,-37,296,75},3,UI_CREAM);
    ui_label(ui_display,"DEMO",0,1,81,UI_CREAM);
    rlPopMatrix();
}

static void plate(float x, float y, float w, float h, Color c) {
    float l = x-w/2, r = x+w/2, t = y-h/2, b = y+h/2;
    Vector2 strip[] = {{l,y},{l+19,b},{l+19,t},{r-19,b},{r-19,t},{r,y}};
    DrawTriangleStrip(strip,6,c);
}

static void button(const char *text, float x, float y, bool active, bool enabled) {
    Color bg = active ? UI_WINE : (Color){55,43,78,255};
    Color fg = active ? UI_CREAM : UI_GOLD;
    if (!enabled) {
        bg = (Color){90,87,108,255};
        fg = (Color){170,166,180,255};
    }
    int w = active ? 336 : 312;
    plate(x,y+3,w+10,61,UI_INK);
    plate(x,y,w,51,enabled ? UI_GOLD : fg);
    plate(x,y,w-9,46,bg);
    plate(x,y-4,w-16,36,active ? ruby : ColorBrightness(bg,.07f));
    DrawRectangle(x-w/2+20,y-25,w-40,2,enabled ? UI_CREAM : fg);
    for (int side = -1; side <= 1; side += 2) {
        int px = x + side*(w/2-24);
        ui_diamond(px,y,active ? 8 : 4,fg);
        if (active) ui_diamond(px,y,4,UI_GOLD);
    }
    if (!enabled) {
        DrawRing((Vector2){x-55,y-3},4,7,180,360,16,fg);
        DrawRectangleRounded((Rectangle){x-64,y-3,18,14},.25f,6,fg);
    }
    ui_label(ui_display,text,x,y+3,30,UI_INK);
    ui_label(ui_display,text,x,y,30,enabled ? UI_CREAM : fg);
}

typedef enum {
    LOCKED, NEW_GAME, CONTINUE, LOAD, OPTIONS, EXIT, RESUME, SAVE, TO_TITLE,
    MODE, SYNC, LIMIT, FOV, SOUND, BACK, CANCEL, REPLACE
} Action;

typedef struct {
    const char *name;
    Action action;
} Choice;

static void select_action(Game *g, Action action) {
    switch (action) {
        case NEW_GAME:
            if (g->has_save || g->page == PAUSE) g->confirm_restart = true;
            else game_start(g);
            break;
        case CONTINUE: game_continue(g); break;
        case LOAD:
            if (g->has_save) g->confirm_load = true;
            else game_manual_continue(g);
            break;
        case OPTIONS: g->graphics = true; break;
        case EXIT: g->quit = true; break;
        case RESUME: g->page = PLAY; break;
        case SAVE: manual_save(g); break;
        case TO_TITLE: game_title(g); break;
        case MODE: g->borderless = !g->borderless; break;
        case SYNC: g->vsync = !g->vsync; break;
        case LIMIT: g->fps = g->fps == 60 ? 120 : g->fps == 120 ? 0 : 60; break;
        case FOV: g->fov = g->fov >= 90 ? 50 : g->fov+10; break;
        case SOUND: g->muted = !g->muted; break;
        case BACK: g->graphics = false; break;
        case REPLACE:
            if (g->confirm_load) game_manual_continue(g);
            else game_start(g);
            break;
        case CANCEL: g->confirm_restart = g->confirm_load = false; break;
        case LOCKED: break;
    }
}

static void choices(Game *g, Vector2 mouse, bool interactive, int x, int y,
                    const Choice *items, int count) {
    static Action panel, selected;
    int first = items[0].action == LOCKED, current = first;
    if (!interactive || panel != items[0].action) selected = items[first].action;
    panel = items[0].action;
    int hover = -1;
    for (int i = first; i < count; i++) {
        if (items[i].action == selected) current = i;
        if (fabsf(mouse.x-x)<164 && fabsf(mouse.y-y-i*66)<28) hover = i;
    }
    bool click = interactive && hover >= 0 && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    if (interactive) {
        if (hover >= 0 && (click || Vector2LengthSqr(GetMouseDelta())>0)) current = hover;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) current = current+1<count ? current+1 : first;
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) current = current>first ? current-1 : count-1;
    }
    selected = items[current].action;
    for (int i = 0; i < count; i++)
        button(items[i].name,x,y+i*66,i == current,items[i].action != LOCKED);
    if (interactive && (click || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)))
        select_action(g,selected);
}

static void pause_guide(void) {
    static const char *keys[][2] = {
        {"W / S","Walk forward / back"}, {"A / D","Turn"}, {"Mouse","Look around"},
        {"Space","Jump"}, {"Shift / LMB","Tap to sprint"}, {"E","Interact"}, {"E","Eat an apple"},
        {"Q","Load one apple"}, {"R","Pull / release cart"}, {"T","Travel at a well"}, {"J","Journal"}
    };
    ui_page((Rectangle){630,174,436,432});
    ui_label(ui_display,"CONTROLS",848,215,36,UI_WINE);
    for (int i = 0; i < 11; i++) {
        DrawTextEx(ui_body,keys[i][0],(Vector2){686,243+i*30},24,1,UI_WINE);
        DrawTextEx(ui_body,keys[i][1],(Vector2){812,243+i*30},24,1,UI_INK);
    }
}

static void save_panel(const Game *g) {
    const char *rule = save_rule(g);
    ui_page((Rectangle){186,168,908,384});
    ui_label(ui_display,"NAME YOUR SAVE",640,232,53,UI_WINE);
    ui_label(ui_body,TextFormat("%d / 63",(int)strlen(g->save_name)),984,272,20,UI_WINE);
    DrawRectangleRounded((Rectangle){240,293,800,66},.28f,6,UI_INK);
    const char *name = g->save_name;
    while (*name && MeasureTextEx(ui_body,name,30,1).x>730) name++;
    ui_label(ui_body,TextFormat("%s|",name),640,326,30,UI_CREAM);
    ui_label(ui_body,rule ? rule : "Ready to save",640,401,26,rule ? UI_WINE : UI_INK);
    if (g->has_manual) ui_label(ui_body,"Saving will replace your previous manual save.",640,441,23,UI_WINE);
    ui_label(ui_body,"Enter   Save           Esc   Cancel",640,494,25,UI_INK);
}

void menu_draw(Game *g, bool interactive) {
    float w = GetScreenWidth(), h = GetScreenHeight();
    float scale = fminf(w/1280,h/720);
    float x = (w-1280*scale)*.5f, y = (h-720*scale)*.5f;
    Vector2 mouse = {(GetMouseX()-x)/scale,(GetMouseY()-y)/scale};
    if (g->graphics || g->page == PAUSE || g->confirm_restart || g->confirm_load)
        DrawRectangle(0,0,w,h,(Color){20,14,38,156});
    rlPushMatrix();
    rlTranslatef(x,y,0);
    rlScalef(scale,scale,1);
    if (g->naming) save_panel(g);
    else if (g->confirm_restart || g->confirm_load) {
        ui_page((Rectangle){269,161,742,391});
        ui_label(ui_display,g->confirm_load ? "LOAD SAVE?" : "START OVER?",640,228,61,UI_WINE);
        if (g->confirm_load) {
            int size = 24;
            while (size>10 && MeasureTextEx(ui_body,g->manual_name,size,1).x>674) size--;
            ui_label(ui_body,g->manual_name,640,280,size,UI_WINE);
        }
        ui_label(ui_body,"This will replace your current autosave.",640,g->confirm_load ? 323 : 297,30,UI_INK);
        Choice items[] = {{"CANCEL",CANCEL},{g->confirm_load ? "LOAD SAVE" : "START OVER",REPLACE}};
        choices(g,mouse,interactive,640,389,items,2);
    } else if (g->graphics) {
        headline("SETTINGS",640,120,87,UI_CREAM);
        Choice items[] = {
            {g->borderless ? "BORDERLESS" : "WINDOWED",MODE},
            {g->vsync ? "V-SYNC ON" : "V-SYNC OFF",SYNC},
            {g->fps ? TextFormat("%d FPS",g->fps) : "UNLIMITED",LIMIT},
            {TextFormat("FOV   %d",g->fov),FOV},
            {g->muted ? "SOUND OFF" : "SOUND ON",SOUND}, {"BACK",BACK}
        };
        choices(g,mouse,interactive,640,235,items,6);
    } else if (g->page == TITLE) {
        Choice items[5];
        int n = 0;
        if (!g->demo && g->has_save) items[n++] = (Choice){"CONTINUE",CONTINUE};
        items[n++] = (Choice){g->has_save && !g->demo ? "NEW GAME" : "PLAY", g->demo ? LOCKED : NEW_GAME};
        if (!g->demo && g->has_manual) items[n++] = (Choice){"LOAD SAVE",LOAD};
        items[n++] = (Choice){"SETTINGS",OPTIONS};
        items[n++] = (Choice){"QUIT",EXIT};
        title(n==5);
        if (g->demo) demo_stamp();
        choices(g,mouse,interactive,340,448-(n-3)*23,items,n);
    } else if (g->page == PAUSE) {
        headline("PAUSED",640,92,85,UI_CREAM);
        pause_guide();
        Choice items[] = {{"RESUME",RESUME},{"SAVE GAME",SAVE},{"NEW GAME",NEW_GAME},
                          {"SETTINGS",OPTIONS},{"TITLE SCREEN",TO_TITLE},{"QUIT",EXIT}};
        choices(g,mouse,interactive,398,226,items,6);
    } else if (!g->free_camera) hud_draw(g,-x/scale,-y/scale);
    rlPopMatrix();
}

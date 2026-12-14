#include "view.h"
#include "raymath.h"
#include "rlgl.h"
#include <stdio.h>
#include <string.h>

static const Color shade = {35,23,45,222}, green = {54,126,61,255};

static float fit(Font font, const char *s, float size, float width) {
    while (size > 14 && MeasureTextEx(font,s,size,1).x > width) size--;
    return size;
}

// Preserve authored breaks, wrapping at the last space that fits on each line.
static void paragraph(const char *text, Rectangle area, float size) {
    char copy[1200];
    if (!text) return;
    for (;;) {
        snprintf(copy,sizeof copy,"%s",text);
        char *line = copy;
        for (char *p = copy; *p; p++) {
            if (*p == '\n') line = p+1;
            if (*p != ' ') continue;
            char *end = p+1+strcspn(p+1," \n");
            char next = *end;
            *end = 0;
            if (MeasureTextEx(ui_body,line,size,1).x>area.width) {
                *p = '\n';
                line = p+1;
            }
            *end = next;
        }
        if (MeasureTextEx(ui_body,copy,size,1).y<=area.height || size<=16) break;
        size--;
    }
    DrawTextEx(ui_body,copy,(Vector2){area.x,area.y},size,1,UI_INK);
}

static void apple(float x, float y, float scale, bool gold) {
    rlPushMatrix();
    rlTranslatef(x,y,0);
    rlRotatef(-12,0,0,1);
    rlScalef(scale,scale,1);
    DrawLineEx((Vector2){0,-8},(Vector2){-6,-33},7,UI_INK);
    rlPushMatrix();
    rlTranslatef(10,-23,0);
    rlRotatef(-24,0,0,1);
    DrawEllipse(0,0,15,9,UI_INK);
    DrawEllipse(0,0,12,6,(Color){137,199,45,255});
    DrawLineEx((Vector2){-11,1},(Vector2){5,0},2,green);
    rlPopMatrix();
    Color base = gold ? (Color){235,132,24,255} : UI_WINE;
    Color top = gold ? UI_GOLD : (Color){243,58,52,255};
    for (int i=0; i<3; i++) {
        Color c = i==0 ? UI_INK : i==1 ? base : top;
        for (int s=-1; s<=1; s+=2) {
            DrawCircle(9*s,3-i*2,21-i*3,c);
            DrawCircle(7*s,14-i*4,18-i*3,c);
        }
    }
    DrawCircle(-13,-7,5,UI_CREAM);
    DrawCircle(-17,2,2,UI_CREAM);
    rlPopMatrix();
}

static void inventory(const Game *g, float x, float y) {
    rlPushMatrix();
    rlTranslatef(x,y,0);
    const char *total = TextFormat("%d / %d",g->tribute,GOAL);
    float digits = MeasureTextEx(ui_display,total,23,1).x;
    DrawRectangleRounded((Rectangle){34,46,208,43},.8f,8,shade);
    DrawRectangleRounded((Rectangle){14,7,169+digits,53},.72f,8,UI_INK);
    DrawRectangleRounded((Rectangle){14,7,169+digits,49},.72f,8,UI_GOLD);
    DrawRectangleRounded((Rectangle){16,9,165+digits,45},.72f,8,UI_INK);
    ui_label(ui_display,"TRIBUTE",107,32,22,UI_GOLD);
    ui_label(ui_display,total,161+digits/2,32,23,UI_CREAM);
    ui_label(ui_body,"Bag",92,72,23,UI_GOLD);
    ui_label(ui_body,TextFormat("%d / %d",g->bag,g->pack ? 13 : 12),164,72,24,WHITE);
    if (g->pulling || g->cargo) {
        DrawRectangleRounded((Rectangle){34,92,208,34},.8f,8,shade);
        ui_label(ui_body,"Cart",92,109,23,UI_GOLD);
        ui_label(ui_body,TextFormat("%d / %d",g->cargo,CART_CAP),164,109,24,WHITE);
    }
    apple(33,41,1.08f,g->gold);
    rlPopMatrix();
}

// West is up. North (negative Z) is to the right.
static Vector2 on_map(Vector3 p) {
    return (Vector2){(NORTH+SOUTH)*.5f-p.z,p.x};
}

static void minimap(const Game *g, float x, float y) {
    rlPushMatrix();
    rlTranslatef(x,y,0);
    DrawCircle(0,3,84,UI_INK);
    DrawCircle(0,0,83,UI_INK);
    DrawCircle(0,0,80,UI_GOLD);
    DrawCircle(0,0,77,UI_INK);
    DrawCircle(0,0,74,(Color){233,206,142,255});
    DrawCircle(0,0,68,(Color){161,192,100,255});
    for (int i = 0; i < 16; i++) {
        float a = i*PI/8;
        ui_diamond(cosf(a)*77,sinf(a)*77,i%4 ? 2 : 5,UI_CREAM);
    }
    if (g->compass) {
        static const char *dir[] = {"N","E","S","W"};
        for (int i=0; i<4; i++) {
            int px = roundf(cosf(i*PI/2)*82), py = roundf(sinf(i*PI/2)*82);
            DrawCircle(px,py,14,UI_INK);
            ui_label(ui_display,dir[i],px,py,20,UI_CREAM);
        }
    }
    const Color road = {253,223,154,255};
    Vector2 altar = on_map(landmark(ALTAR));
    Vector2 castle = on_map(landmark(CASTLE));
    Vector2 farm = on_map(landmark(FARM));
    Vector2 cottage = on_map(landmark(COTTAGE));
    Vector2 summit = on_map(landmark(SUMMIT));
    Vector2 ruins = on_map(landmark(RUINS));
    DrawCircleV(on_map(landmark(ORCHARD)),15,(Color){121,172,83,255});
    DrawCircleV(summit,12,(Color){193,162,114,255});
    DrawCircleV(summit,8,(Color){220,192,137,255});
    DrawLineEx(farm,on_map(landmark(ORCHARD)),3,road);
    DrawLineEx(farm,altar,3,road);
    DrawLineEx(altar,cottage,3,road);
    DrawLineEx(cottage,ruins,3,road);
    DrawLineEx(ruins,(Vector2){-36,-7},3,road);
    DrawLineEx((Vector2){-36,-7},altar,3,road);
    DrawLineEx(altar,castle,3,road);
    DrawLineEx(farm,(Vector2){26,CROSSING_X},3,road);
    DrawLineEx((Vector2){26,CROSSING_X},castle,3,road);
    int river = on_map((Vector3){0,0,RIVER_SOUTH}).x;
    DrawRectangle(river,-62,RIVER_SOUTH-RIVER_NORTH,124,(Color){71,165,193,255});
    DrawRectangle(river-2,CROSSING_X-2,10,4,UI_WINE);
    for (int i=0; i<tree_count(); i++) {
        Vector2 p = on_map(tree_pos(i));
        DrawCircleV(p,3.6f,green);
        DrawCircleV(p,1.5f,UI_WINE);
    }
    for (int i=0; i<LANDMARK_COUNT; i++) {
        if (i==ROYAL || i==ORCHARD || i==CASTLE) continue;
        Vector2 p = on_map(landmark(i));
        DrawCircleV(p,3.2f,UI_INK);
        DrawCircleV(p,2,UI_CREAM);
    }
    ui_crown(castle.x,castle.y,.24f,0);
    if (g->cart) DrawCircleV(on_map(g->wagon),4,UI_WINE);
    if (!g->won) {
        Vector2 goal = on_map(destination(g));
        ui_diamond(goal.x,goal.y,10,UI_INK);
        ui_diamond(goal.x,goal.y,8,UI_GOLD);
        ui_diamond(goal.x,goal.y,4,UI_WINE);
    }
    Vector2 player = on_map(g->player);
    rlTranslatef(player.x,player.y,0);
    rlRotatef(g->heading*RAD2DEG,0,0,1);
    DrawTriangle((Vector2){12,0},(Vector2){-7,-8},(Vector2){-7,8},UI_INK);
    DrawTriangle((Vector2){8,0},(Vector2){-5,-5},(Vector2){-5,5},WHITE);
    rlPopMatrix();
}

typedef enum { QUEST, PROMPT, NOTICE } Caption;

static void caption(const char *text, float y, float size, float limit, Caption style) {
    size = fit(ui_body,text,size,limit);
    float w = MeasureTextEx(ui_body,text,size,1).x + (style==QUEST ? 78 : 54);
    if (style==PROMPT) {
        DrawRectangleRounded((Rectangle){637-w/2,y-26,w+6,55},.7f,8,UI_INK);
        DrawRectangleRounded((Rectangle){638-w/2,y-25,w+4,50},.7f,8,UI_GOLD);
    }
    DrawRectangleRounded((Rectangle){640-w/2,y-23,w,46},.7f,8,shade);
    if (style==QUEST) {
        ui_diamond(668-w/2,y,10,UI_GOLD);
        ui_diamond(668-w/2,y,5,UI_WINE);
    }
    ui_label(ui_body,text,style==QUEST ? 651 : 640,y,size,UI_CREAM);
}

static void meter(float x, float y, float width, float amount, Color tint) {
    DrawRectangleRounded((Rectangle){x-3,y-3,width+6,16},1,8,UI_INK);
    if (amount>0) DrawRectangleRounded((Rectangle){x,y,width*amount,10},1,8,tint);
}

static void explore(const Game *g, float left, float top) {
    float bottom = 720-top;
    inventory(g,left+22,top+22);
    minimap(g,1170-left,top+107);
    if (g->demon_time<=0) caption(objective(g),top+51,25,553,QUEST);
    if (g->notice_time>0) caption(g->notice,bottom-130,25,924,NOTICE);
    if (g->prompt[0]) caption(g->prompt,bottom-69,28,842,PROMPT);
    if (g->breath>=0) {
        caption(TextFormat("Air   %.1f s",g->breath),bottom-198,25,216,NOTICE);
        meter(562,bottom-178,156,g->breath/3,SKYBLUE);
    } else if (g->sprint>0) meter(570,bottom-35,140,g->sprint,UI_GOLD);
    DrawRectangleRounded((Rectangle){left+25,bottom-66,140,39},.6f,8,shade);
    ui_label(ui_display,"J",left+48,bottom-46,24,UI_GOLD);
    ui_label(ui_body,"Journal",left+108,bottom-46,23,UI_CREAM);
}

static void sign(const char *text, float x, float y) {
    if (!text || !*text) return;
    float size = fit(ui_display,text,26,480);
    float w = MeasureTextEx(ui_display,text,size,1).x+66;
    DrawRectangleRounded((Rectangle){x-w/2-3,y-24,w+6,51},.25f,6,UI_INK);
    DrawRectangleRounded((Rectangle){x-w/2,y-21,w,42},.22f,6,UI_GOLD);
    DrawRectangleRounded((Rectangle){x-w/2+2,y-19,w-4,38},.2f,6,UI_WINE);
    ui_label(ui_display,text,x,y,size,UI_CREAM);
}

static void dialogue(const Game *g) {
    float y = g->modal==ENDING ? 386 : 432;
    ui_page((Rectangle){124,y,1032,674-y});
    sign(g->speaker,381,y);
    bool title = g->heading_text && *g->heading_text;
    if (title) {
        float size = fit(ui_display,g->heading_text,34,945);
        DrawTextEx(ui_display,g->heading_text,(Vector2){171,y+38},size,1,UI_WINE);
    }
    float start = y+(title ? 79 : 39);
    paragraph(g->message,(Rectangle){171,start,940,626-start},29);
    ui_label(ui_body,"E    Continue",1016,641,24,UI_WINE);
    ui_diamond(1106,641,7,UI_WINE);
}

static void journal(const Game *g) {
    DrawRectangleRounded((Rectangle){101,62,1078,599},.06f,6,UI_WINE);
    ui_page((Rectangle){125,84,339,545});
    ui_page((Rectangle){481,84,674,545});
    DrawRectangle(166,65,32,82,UI_WINE);
    DrawTriangle((Vector2){166,147},(Vector2){198,147},(Vector2){182,128},UI_CREAM);
    ui_label(ui_display,"JOURNAL",295,179,54,UI_WINE);
    apple(295,296,1.85f,g->gold);
    ui_crown(278,239,.84f,-14);
    ui_label(ui_display,TextFormat("%d / %d",g->tribute,GOAL),295,391,35,UI_INK);
    ui_label(ui_body,"Apples offered",295,422,24,UI_WINE);
    const char *quest = objective(g);
    ui_label(ui_display,"NEXT TASK",295,504,25,UI_WINE);
    ui_label(ui_body,quest,295,542,fit(ui_body,quest,25,287),UI_INK);
    sign(g->speaker,818,86);
    float size = fit(ui_display,g->heading_text,44,578);
    ui_label(ui_display,g->heading_text,818,164,size,UI_WINE);
    paragraph(g->message,(Rectangle){528,217,580,323},26);
    ui_label(ui_body,"Left / Right    Turn page            J    Close",818,580,24,UI_WINE);
}

static void tutorial(const Game *g) {
    ui_page((Rectangle){121,76,1038,565});
    sign(g->speaker,640,77);
    apple(184,141,1,false);
    apple(1096,141,1,false);
    float size = fit(ui_display,g->heading_text,45,827);
    ui_label(ui_display,g->heading_text,640,143,size,UI_WINE);
    paragraph(g->message,(Rectangle){174,192,932,334},26);
    ui_label(ui_body,TextFormat("Hold E to continue      %.1f s",8-g->hold),640,563,27,UI_WINE);
    meter(435,590,410,g->hold/8,UI_GOLD);
}

static void review(const Game *g) {
    ui_page((Rectangle){205,191,870,338});
    sign(g->speaker,640,191);
    ui_label(ui_display,g->heading_text,640,259,38,UI_WINE);
    ui_label(ui_body,g->message,640,311,32,UI_INK);
    ui_label(ui_display,g->repeat ? "NO" : "YES",g->repeat ? 756 : 524,390,27,UI_INK);
    sign(g->repeat ? "YES" : "NO",g->repeat ? 524 : 756,390);
    ui_label(ui_body,"Left / Right    Choose            E    Confirm",640,467,24,UI_WINE);
}

void hud_draw(const Game *g, float left, float top) {
    if (g->modal==BOOK || g->modal==TUTORIAL || g->modal==REVIEW)
        DrawRectangleRec((Rectangle){left,top,1280-2*left,720-2*top},Fade(UI_INK,.55f));
    switch (g->modal) {
        case NONE: explore(g,left,top); break;
        case BOOK: journal(g); break;
        case TUTORIAL: tutorial(g); break;
        case REVIEW: review(g); break;
        case TALK: case REWARD: case ENDING: dialogue(g); break;
    }
}

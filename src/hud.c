#include "view.h"
#include "adventure.h"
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

static void coin_icon(float x, float y, float r) {
    DrawCircleV((Vector2){x,y+2},r+1,UI_INK);
    DrawCircleV((Vector2){x,y},r,(Color){211,120,36,255});
    DrawCircleV((Vector2){x,y-1},r*.92f,UI_GOLD);
    DrawCircleV((Vector2){x,y-1},r*.727f,(Color){228,136,31,255});
    ui_diamond(x,y-1,r*.59f,(Color){255,241,125,255});
    DrawCircleV((Vector2){x-r*.43f,y-r*.63f},r*.15f,UI_CREAM);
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
    DrawRectangleRounded((Rectangle){34,92,208,34},.8f,8,shade);
    coin_icon(57,109,13+6*sinf(PI*g->coin_flash/.38f));
    ui_label(ui_body,"Coins",99,109,23,UI_GOLD);
    ui_label(ui_body,TextFormat("%d",g->coins),164,109,24,g->coin_flash ? UI_GOLD : WHITE);
    if (g->pulling || g->cargo) {
        DrawRectangleRounded((Rectangle){34,129,208,34},.8f,8,shade);
        ui_label(ui_body,"Cart",92,146,23,UI_GOLD);
        ui_label(ui_body,TextFormat("%d / %d",g->cargo,CART_CAP),164,146,23,WHITE);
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
    static const char *dir[] = {"N","E","S","W"};
    for (int i=0; i<(g->compass ? 4 : 1); i++) {
        int px = roundf(cosf(i*PI/2)*82), py = roundf(sinf(i*PI/2)*82);
        DrawCircle(px,py,14,UI_INK);
        ui_label(ui_display,dir[i],px,py,20,i ? UI_CREAM : UI_GOLD);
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
    DrawLineEx(on_map(landmark(ORCHARD)),on_map(landmark(MILL)),3,road);
    int river = on_map((Vector3){0,0,RIVER_SOUTH}).x;
    DrawRectangle(river,-62,RIVER_SOUTH-RIVER_NORTH,124,(Color){71,165,193,255});
    if (world_access(g) & OPEN_BRIDGE) DrawRectangle(river-2,-2,10,4,UI_WINE);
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

typedef enum { QUEST, NOTICE } Caption;

static void caption(const char *text, float y, float size, float limit, Caption style) {
    size = fit(ui_body,text,size,limit);
    float w = MeasureTextEx(ui_body,text,size,1).x + (style==QUEST ? 78 : 54);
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

static void keycap(const char *key, float x, float y, float w) {
    DrawRectangleRounded((Rectangle){x,y-17,w,36},.37f,6,UI_GOLD);
    DrawRectangleRounded((Rectangle){x,y-17,w,31},.37f,6,UI_CREAM);
    if (strchr("<>^v",*key)) {
        float angle=*key=='<' ? 180 : *key=='^' ? -90 : *key=='v' ? 90 : 0;
        rlPushMatrix();
        rlTranslatef(x+w/2,y-2,0);
        rlRotatef(angle,0,0,1);
        DrawRectangle(-9,-2,15,4,UI_INK);
        DrawTriangle((Vector2){10,0},(Vector2){0,-8},(Vector2){0,8},UI_INK);
        rlPopMatrix();
    } else ui_label(ui_display,key,x+w/2,y-1,24,UI_INK);
}

// Each entry is a key followed by an action, e.g. "E Get|Q Load|R Pull".
static void action_bar(const Game *g, float y) {
    const char *prompt = g->prompt;
    bool hold = g->required_hold>0;
    if (g->modal==BOOK) prompt = "<> Browse|J Close";
    else if (g->modal==SHOP) {
        const Product *item=&stock[g->shop_item];
        prompt=owns_upgrade(g,g->shop_item) || g->coins<item->price ?
            "^v Browse|Esc Leave" : "^v Browse|E Buy|Esc Leave";
    }
    else if (g->modal==REVIEW) {
        if (g->review_mode==REVIEW_WAIT) prompt="E Extend reflection time";
        else prompt = g->review_mode==REVIEW_COLUMN ? "^v Choose|E Confirm" : "<> Choose|E Confirm";
    }
    else if (hold) prompt = "E Hold to continue";
    if (!*prompt) return;

    char copy[sizeof g->prompt];
    snprintf(copy,sizeof copy,"%s",prompt);
    char *keys[3], *verbs[3];
    float widths[3], caps[3], total = hold ? 170 : 0;
    int n = 0;
    for (char *p=copy; p && *p && n<3; n++) {
        keys[n] = p;
        char *end = strchr(p,'|');
        if (end) *end++ = 0;
        char *space = strchr(p,' ');
        if (!space) break;
        *space = 0;
        verbs[n] = space+1;
        caps[n] = (*p=='<' || *p=='^') ? 74 : *p=='E' && p[1] ? 56 : 35;
        widths[n] = caps[n]+11+MeasureTextEx(ui_body,verbs[n],27,1).x;
        total += widths[n] + (n ? 37 : 0);
        p = end;
    }
    if (!n) return;
    float x = 640-total/2;
    DrawRectangleRounded((Rectangle){x-24,y-32,total+48,68},.55f,8,UI_INK);
    DrawRectangleRounded((Rectangle){x-21,y-29,total+42,58},.49f,8,UI_GOLD);
    DrawRectangleRounded((Rectangle){x-19,y-27,total+38,54},.45f,8,UI_INK);
    for (int i=0; i<n; i++) {
        if (i) {
            ui_diamond(x+18,y,4,UI_GOLD);
            x += 37;
        }
        keycap(keys[i],x,y,caps[i]==74 ? 35 : caps[i]);
        if (caps[i]==74) keycap(keys[i]+1,x+39,y,35);
        DrawTextEx(ui_body,verbs[i],(Vector2){x+caps[i]+11,y-14},27,1,UI_CREAM);
        x += widths[i];
    }
    if (hold) {
        float elapsed = Clamp(g->hold/g->required_hold,0,1);
        // Only the fill slows down. The timer still counts real seconds.
        float pct = elapsed + .7f*elapsed*(1-elapsed);
        DrawRectangleRounded((Rectangle){x+18,y-6,85,12},1,8,(Color){112,79,109,255});
        if (pct>0) DrawRectangleRounded((Rectangle){x+18,y-6,85*pct,12},1,8,UI_GOLD);
        float remaining = g->closing ? 0.f : ceilf((g->required_hold-g->hold)*10-.001f)/10;
        ui_label(ui_body,TextFormat("%.1f s",remaining),x+140,y,24,UI_GOLD);
    }
}

// A little overshoot on arrival, then a faster, accelerating exit.
static void pop_at(float x, float y, float open, bool closing, float lift) {
    float u=1-Clamp(open,0,1);
    float scale=closing ? 1-u*u : 1+u*u*(1.1f-2.1f*u);
    rlPushMatrix();
    rlTranslatef(x,y+lift*u*u,0);
    rlRotatef((closing ? 1.8f : -2.5f)*u*u,0,0,1);
    rlScalef(scale,scale,1);
    rlTranslatef(-x,-y,0);
}

static void greg_warning(const Game *g, float y) {
    int cm=greg_excess_cm(g);
    float pulse=.5f+.5f*cosf(2*PI*1.25f*g->time);
    Color red=ColorLerp(UI_WINE,(Color){213,43,49,255},pulse);
    pop_at(640,y,g->greg_warning,!cm,-14);
    DrawRectangleRounded((Rectangle){407,y-45,466,94},.35f,8,UI_INK);
    DrawRectangleRounded((Rectangle){411,y-41,458,86},.3f,8,UI_GOLD);
    DrawRectangleRounded((Rectangle){414,y-38,452,80},.27f,8,red);
    for (int x=454;x<=826;x+=372) {
        float r=20+3*pulse;
        DrawTriangle((Vector2){x,y-r-3},(Vector2){x-r-2,y+r-3},(Vector2){x+r+2,y+r-3},UI_GOLD);
        ui_label(ui_display,"!",x,y+3,29,UI_INK);
    }
    ui_label(ui_display,"TOO FAR FROM GREG",640,y-14,32,UI_CREAM);
    const char *detail=TextFormat("%d cm outside Greg's immediate vicinity",cm);
    ui_label(ui_body,detail,640,y+19,fit(ui_body,detail,20,314),WHITE);
    rlPopMatrix();
}

static void speech(const Game *g, float left, float top) {
    Camera3D camera = game_camera(g);
    Vector3 head = Vector3Add(g->greg,(Vector3){0,1.76f,0});
    Vector3 forward = Vector3Subtract(camera.target,camera.position);
    if (Vector3DotProduct(forward,Vector3Subtract(head,camera.position))<=0) return;
    Vector2 screen = GetWorldToScreen(head,camera);
    float scale = GetScreenWidth()/(1280-2*left);
    float px = left+screen.x/scale, py = top+screen.y/scale;
    if (px<left || px>1280-left || py<top || py>720-top) return;

    char lines[128];
    snprintf(lines,sizeof lines,"%s",g->bubble);
    if (MeasureTextEx(ui_body,lines,25,1).x>420) {
        char *mid = lines+strlen(lines)/2, *split = strchr(mid,' ');
        if (split) *split = '\n';
    }
    float size = fit(ui_body,lines,25,456);
    Vector2 dim = MeasureTextEx(ui_body,lines,size,1);
    float w = dim.x+44, h = dim.y+26;
    float x = Clamp(px-w/2,left+20,1260-left-w);
    float y = Clamp(py-h-27,top+(g->greg_warning ? 195 : 91),480-top-h);
    float inventory_bottom = top+((g->pulling || g->cargo) ? 197 : 161);
    if (y<inventory_bottom && x<left+355) x = left+355;
    if (y<top+215 && x+w>1060-left) x = 1060-left-w;
    float tx = Clamp(px,x+35,x+w-35);
    pop_at(tx,y+h+20,fminf((3.35f-g->bubble_time)/.2f,g->bubble_time/.15f),g->bubble_time<.15f,0);
    DrawRectangleRounded((Rectangle){x-4,y-4,w+8,h+11},.6f,8,UI_INK);
    DrawTriangle((Vector2){tx-20,y+h},(Vector2){tx+8,y+h+26},(Vector2){tx+18,y+h},UI_INK);
    DrawRectangleRounded((Rectangle){x,y,w,h},.56f,8,UI_CREAM);
    DrawTriangle((Vector2){tx-17,y+h-2},(Vector2){tx+6,y+h+17},(Vector2){tx+13,y+h-2},UI_CREAM);
    DrawTextEx(ui_body,lines,(Vector2){x+22,y+12},size,1,UI_INK);
    rlPopMatrix();
}

static void stamina(const Game *g, float left, float top) {
    if (!g->effort || g->drowning || g->flight || g->eating) return;
    Camera3D cam=game_camera(g);
    Vector3 head=render_player(g);
    head.y+=g->gold ? 2.48f : 2.15f;
    Vector2 screen=GetWorldToScreen(head,cam);
    float scale=GetScreenWidth()/(1280-2*left);
    float x=Clamp(left+screen.x/scale,left+108,1172-left);
    float y=Clamp(top+screen.y/scale,top+(g->greg_warning ? 213 : 107),510-top);
    float remaining=1-g->effort;
    Color fill=g->rest_progress ? UI_GOLD : remaining<.25f ? (Color){255,85,54,255} : (Color){126,239,73,255};
    rlPushMatrix();
    rlTranslatef(x,y,0);
    DrawRectangleRounded((Rectangle){-77,-11,164,23},1,8,UI_INK);
    DrawRectangleRounded((Rectangle){-72,-7,155,14},1,8,UI_WINE);
    if (remaining>0) DrawRectangleRounded((Rectangle){-72,-7,155*remaining,14},1,8,fill);
    for (int i=1;i<5;i++) DrawRectangle(-72+31*i,-7,2,14,UI_INK);
    DrawCircle(-82,0,18,UI_INK);
    DrawCircle(-82,0,14,g->rest_progress ? UI_WINE : (Color){71,56,75,255});
    DrawTriangle((Vector2){-78,-12},(Vector2){-91,2},(Vector2){-81,2},UI_GOLD);
    DrawTriangle((Vector2){-86,12},(Vector2){-73,-2},(Vector2){-83,-2},UI_GOLD);
    rlPopMatrix();
}

static void explore(const Game *g, float left, float top) {
    float bottom = 720-top;
    inventory(g,left+22,top+22);
    minimap(g,1170-left,top+107);
    if (g->demon_time<=0) caption(objective(g),top+51,25,553,QUEST);
    if (g->notice_time>0) {
        pop_at(640,bottom-130,fminf(g->notice_age/.18f,g->notice_time/.14f),g->notice_time<.14f,14);
        caption(g->notice,bottom-130,25,924,NOTICE);
        rlPopMatrix();
    }
    if (g->greg_warning>0) greg_warning(g,top+134);
    if (g->bubble_time>0 && g->bubble) speech(g,left,top);
    if (g->breath>=0) {
        caption(TextFormat("Air   %.1f s",g->breath),bottom-198,25,216,NOTICE);
        meter(562,bottom-178,156,g->breath/3,SKYBLUE);
    } else stamina(g,left,top);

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
    float y = g->modal==ENDING ? 337 : 409;
    if (g->modal==TALK && strlen(g->message)>230) y = 321;
    ui_page((Rectangle){124,y,1032,603-y});
    sign(g->speaker,381,y);
    bool title = g->heading_text && *g->heading_text;
    if (title) {
        float size = fit(ui_display,g->heading_text,34,945);
        DrawTextEx(ui_display,g->heading_text,(Vector2){171,y+38},size,1,UI_WINE);
    }
    float start = y+(title ? 79 : 39);
    paragraph(g->message,(Rectangle){171,start,940,581-start},29);
}

static void journal(const Game *g) {
    DrawRectangleRounded((Rectangle){101,62,1078,551},.06f,6,UI_WINE);
    ui_page((Rectangle){125,84,339,500});
    ui_page((Rectangle){481,84,674,500});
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
    paragraph(g->message,(Rectangle){528,217,580,344},26);
}

static void tutorial(const Game *g) {
    ui_page((Rectangle){121,76,1038,524});
    sign(g->speaker,640,77);
    apple(184,141,1,false);
    apple(1096,141,1,false);
    float size = fit(ui_display,g->heading_text,45,827);
    ui_label(ui_display,g->heading_text,640,143,size,UI_WINE);
    paragraph(g->message,(Rectangle){174,192,932,370},strlen(g->message)>620 ? 26 : 31);
}

static void shop(const Game *g) {
    ui_page((Rectangle){212,98,856,503});
    sign("Upgrades",376,98);
    ui_label(ui_display,"Morris's Shop",447,168,50,UI_WINE);
    DrawRectangleRounded((Rectangle){809,138,188,53},.85f,8,UI_INK);
    coin_icon(844,164,18);
    ui_label(ui_display,TextFormat("%d",g->coins),916,166,30,UI_CREAM);
    for (int i=0;i<STOCK_COUNT;i++) {
        const Product *item=&stock[i];
        bool selected=i==g->shop_item;
        bool owned=owns_upgrade(g,i);
        float y=240+63*i;
        if (selected) {
            DrawRectangleRounded((Rectangle){254,y-29,772,58},.34f,6,UI_INK);
            DrawRectangleRounded((Rectangle){257,y-26,766,52},.32f,6,UI_WINE);
            ui_diamond(287,y,10,UI_GOLD);
            ui_diamond(287,y,4,UI_CREAM);
        } else DrawRectangleRounded((Rectangle){254,y-28,772,56},.34f,6,Fade(UI_WINE,.064f));
        DrawTextEx(ui_body,item->name,(Vector2){314,y-16},31,1,selected ? UI_CREAM : UI_INK);
        if (owned) ui_label(ui_display,"Owned",923,y,24,selected ? UI_GOLD : UI_WINE);
        else {
            coin_icon(880,y,15);
            ui_label(ui_body,TextFormat("%d",item->price),951,y,30,selected ? UI_CREAM : UI_INK);
        }
    }
    int shortfall=stock[g->shop_item].price-g->coins;
    if (shortfall>0 && !owns_upgrade(g,g->shop_item))
        ui_label(ui_body,TextFormat("%d coin%s short",shortfall,shortfall==1?"":"s"),640,557,25,UI_WINE);
    else {
        ui_diamond(640,557,8,UI_WINE);
        for (int s=-1;s<=1;s+=2) ui_diamond(640+21*s,557,4,UI_WINE);
    }
}

static void review(const Game *g) {
    bool vertical=g->review_mode==REVIEW_COLUMN;
    bool wait=g->review_mode==REVIEW_WAIT;
    bool count=g->review_mode==REVIEW_COUNT;
    const char *title=wait ? "Time for reflection" : count ? "Additional readings" : g->heading_text;
    const char *message=wait ? "Please take a moment to consider what you have just read." :
        count ? "How many more times would you like to read this?" : g->message;
    float y=vertical ? 158 : 191;
    ui_page((Rectangle){205,y,870,vertical ? 340 : 274});
    sign(g->speaker,640,y);
    ui_label(ui_display,title,640,y+68,38,UI_WINE);
    ui_label(ui_body,message,640,y+120,fit(ui_body,message,32,798),UI_INK);
    if (wait) {
        DrawRing((Vector2){640,390},35,40,0,360,72,UI_INK);
        float fraction=g->reflection-floorf(g->reflection);
        DrawRing((Vector2){640,390},36,39,-90,-90+360*fraction,72,UI_GOLD);
        ui_label(ui_display,TextFormat("%d",(int)ceilf(g->reflection)),640,390,37,UI_WINE);
    } else if (count) {
        sign(TextFormat("%d",g->repetitions),640,390);
        for (int s=-1;s<=1;s+=2) {
            if ((s<0 && !g->repetitions) || (s>0 && g->repetitions==3)) continue;
            DrawTriangle((Vector2){640+83*s,390},(Vector2){640+64*s,390-14*s},
                         (Vector2){640+64*s,390+14*s},UI_WINE);
        }
    } else {
        for (int i=0;i<2;i++) {
            const char *answer=i==g->yes_second ? "YES" : "NO";
            int x=vertical ? 640 : i ? 756 : 524;
            int cy=vertical ? 354+67*i : 390;
            if (i==g->selected_second) sign(answer,x,cy);
            else ui_label(ui_display,answer,x,cy,27,UI_INK);
        }
    }
}

void hud_draw(const Game *g, float left, float top) {
    if (g->modal==NONE) {
        if (g->return_time>0) return;
        explore(g,left,top);
        action_bar(g,665-top);
        return;
    }
    bool sheet=g->modal==BOOK || g->modal==SHOP || g->modal==TUTORIAL || g->modal==REVIEW;
    if (sheet)
        DrawRectangleRec((Rectangle){left,top,1280-2*left,720-2*top},Fade(UI_INK,.55f*g->backdrop));
    if (g->panel_open<=0) return;
    pop_at(640,sheet ? 336 : 510,g->panel_open,g->closing,54);
    switch (g->modal) {
        case BOOK: journal(g); break;
        case SHOP: shop(g); break;
        case TUTORIAL: tutorial(g); break;
        case REVIEW: review(g); break;
        case TALK: case REWARD: case ENDING: dialogue(g); break;
        case NONE: break;
    }
    rlPopMatrix();
    pop_at(640,665-top,g->panel_open,g->closing,32);
    action_bar(g,665-top);
    rlPopMatrix();
}

#include "view.h"
#include "adventure.h"
#include "cast.h"
#include "rlgl.h"
#include <stddef.h>

static void shadow(Vector3 p, float radius) {
    p.y=ground_y(p.x,p.z)+.012f;
    DrawCylinder(p,radius,radius,.003f,16,(Color){38,22,57,75});
}

static void sparkle(Vector3 p, float time, float radius) {
    for (int i=0;i<14;i++) {
        float a=i*2.4f+time*3;
        Vector3 offset=Vector3Scale(facing(a),radius*(.6f+.35f*sinf(i+time*2)));
        offset.y=.7f*sinf(i*13+time*4);
        DrawSphereEx(Vector3Add(p,offset),.02f+.04f*fabsf(sinf(time*5+i)),3,5,i%3 ? UI_GOLD : UI_CREAM);
    }
}

static void villager(const Game *g, Actor actor, Vector3 pos, float yaw) {
    bool speaking=g->focus && near_point(g->subject,pos,.1f);
    bool near=near_point(g->player,pos,4);
    Vector3 hero=speaking ? g->framed : g->player;
    bool walking=actor==GREG && g->escort && !g->rest && !greg_excess_cm(g);
    if (speaking || (near && !walking)) yaw=atan2f(hero.x-pos.x,pos.z-hero.z);
    draw_npc(actor,pos,yaw,speaking ? g->time+g->dialogue_time : g->time,walking && !speaking,
             speaking || (actor==GREG && g->bubble_time>0));
}

static void tribute_coins(const Game *g,Camera3D cam) {
    float view=atan2f(cam.position.x-cam.target.x,cam.target.z-cam.position.z);
    for (int i=0;i<COIN_SPOTS;i++) {
        if (!g->coin_piles[i]) continue;
        Vector3 spot=coin_spot(i);
        float angle=view+.87f*sinf(4*g->time+i);
        int count=g->coin_piles[i];
        if (i==g->coin_slot && g->coin_flight>0) {
            float t=g->coin_flight;
            Vector3 p=Vector3Lerp(landmark(ALTAR),spot,t);
            p.y=Lerp(1.35f,.36f,t)+6*t*(1-t);
            shadow(p,.16f);
            draw_coin(p,view+2*PI*t);
            for (int j=1;j<=4;j++) {
                float u=t-.043f*j;
                if (u<=0) break;
                Vector3 tail=Vector3Lerp(landmark(ALTAR),spot,u);
                tail.y=Lerp(1.35f,.36f,u)+6*u*(1-u);
                DrawSphereEx(tail,.019f*(5-j),4,6,j%2 ? UI_CREAM : UI_GOLD);
            }
            count--;
        }
        if (count<=0) continue;
        shadow(spot,.217f);
        spot.y=.37f+.054f*sinf(3*g->time+i);
        draw_coin(spot,angle);
        for (int n=1;n<count && n<3;n++) {
            spot.y+=.21f;
            draw_coin(spot,angle+.6f*n);
        }
    }
}

static LetterPose letter_pose(const Game *g, Vector3 hero, float heading) {
    float t=letter_progress(g);
    float reach=Clamp(t/.34f,0,1);
    float lift=Clamp((t-.43f)/.5f,0,1);
    reach=reach*reach*(3-2*reach);
    lift=lift*lift*(3-2*lift);
    bool posted=g->bridge_stage==LETTER_WAITING;
    Vector3 floor=posted ? landmark(MILL) : g->letter_pos;
    if (posted) {
        floor.z-=.68f;
        floor.y+=1.73f;
    } else floor.y+=.065f;
    float yaw=posted ? 0 : g->letter_yaw;
    Vector3 hands=Vector3Add(hero,Vector3Scale(facing(heading),.76f));
    float tremble=.012f*sinf(39*g->time)+.018f*sinf(6*g->time);
    hands.y+=.115f+lift*(.66f+tremble)+.095f*sinf(PI*lift);
    return (LetterPose){Vector3Lerp(floor,hands,reach),
        yaw+reach*atan2f(sinf(heading-yaw),cosf(heading-yaw)), Lerp(posted ? -90 : 0,0,reach)-23*lift,reach,lift};
}

static void scene_play(const Game *g, Camera3D cam, float time) {
    for (int i=0; i<g->count;i++) {
        if (i==g->rejected && g->reject>=.13f) continue;
        Apple a=g->fruit[i];
        if (!near_point(a.pos,cam.position,37)) continue;
        if (g->pickup>0 && i==g->picked) {
            float t=Clamp((g->pickup-.24f)/.6f,0,1);
            Vector3 hand=Vector3Add(g->player,Vector3Scale(facing(g->heading),.52f));
            hand.y+=.19f+.55f*t;
            a.pos=Vector3Lerp(a.pos,hand,Clamp(t*2,0,1));
            if (t>.75f) a.pos=Vector3Lerp(a.pos,Vector3Add(g->player,(Vector3){0,.6f,0}),4*t-3);
        }
        shadow(a.pos,.18f);
        draw_apple(a.pos,a.roll,i+1==g->fallen_gold);
    }
    if (near_point(cam.position,landmark(ALTAR),36)) tribute_coins(g,cam);
    Vector3 morris=landmark(STALL);
    morris.y=.14f;
    draw_npc(MERCHANT,morris,PI,g->time+g->dialogue_time,false,g->modal==SHOP);
    villager(g,CRIER,landmark(DECREE),PI);
    villager(g,GREG,g->greg,g->greg_yaw);
    villager(g,FARMER,landmark(FARM),2.5f);
    villager(g,KING,landmark(CASTLE),PI);
    villager(g,TEACHER,landmark(SWIM),PI);
    villager(g,WARDEN,landmark(KEEPER),PI);
    if (g->cart) draw_cart(g->wagon,g->wagon_yaw,g->wheel,g->tilt,g->cargo);
    if (!g->gold && !g->relic && !g->fallen_gold) {
        Vector3 p=landmark(RUINS);
        p.y+=1+.1f*sinf(3*time);
        draw_apple(p,0,true);
        sparkle(p,time,.55f);
    }
    if (!g->glove) {
        Vector3 p=landmark(SUMMIT);
        p.y+=1.4f;
        sparkle(p,time,.65f);
        draw_glove(p,time);
    }
    float zoom=focus_amount(g);
    Vector3 hero=Vector3Lerp(render_player(g),g->framed,zoom);
    if (!in_water(hero.x,hero.z)) shadow(hero,.47f);
    if (!g->letter_motion && (g->bridge_stage==LETTER_WAITING || g->bridge_stage==LETTER_DOWN)) {
        LetterPose letter=letter_pose(g,hero,g->heading);
        if (g->bridge_stage==LETTER_DOWN) shadow(letter.center,.45f);
        draw_letter(letter);
    }
    if (g->drowning) {
        float t=1-g->drowning/.78f;
        for (int i=0;i<18;i++) {
            Vector3 p=Vector3Add(hero,Vector3Scale(facing(i*2.4f),(.55f+.1f*(i%6))*t));
            p.y=-.4f+t*(5+i%3)-7*t*t;
            DrawSphereEx(p,.065f,4,5,i%2 ? WHITE : SKYBLUE);
        }
    }
    if (g->flight) {
        Vector3 p=hero;
        p.y+=1.4f;
        sparkle(p,time,.58f);
        DrawSphereEx(p,.2f,8,10,UI_CREAM);
    } else if (g->free_camera || !near_point(cam.position,cam.target,.92f)) {
        float bend=fmaxf(sinf(PI*g->bend/.36f),fminf(1,2*g->recovery));
        if (g->pickup>0) bend=.8f*sinf(PI*g->pickup);
        Vector3 goal=g->offer ? landmark(ALTAR) : g->subject;
        float target=atan2f(goal.x-hero.x,hero.z-goal.z);
        float turn=atan2f(sinf(target-g->heading),cosf(target-g->heading));
        float heading=g->heading+turn*(g->offer ? fminf(1,g->offer*6) : zoom);
        heading+=g->snack_turn*snack_pose(g);
        bool carrying=g->bridge_stage==LETTER_HELD || g->letter_motion;
        LetterPose letter={0};
        if (carrying) {
            letter=letter_pose(g,hero,heading);
            draw_letter(letter);
        }
        draw_hero(hero,heading,g->time+g->dialogue_time*zoom,g->stride,g->velocity.y,
                  g->offer ? 0 : bend,g->pack,g->glove,g->gold,g->pulling && !zoom && !g->offer && !g->pickup && !g->eating,
                  g->reject,g->offer,g->rest_progress,g->eating,
                  carrying ? &letter : NULL);
        if (g->offer>=.45f) {
            Vector3 start=Vector3Add(hero,Vector3Scale(facing(heading),.85f));
            start.y+=g->gold ? 1.93f : 1.25f;
            goal=offer_impact(g);
            float t=(g->offer-.45f)/.55f;
            Vector3 apple=Vector3Lerp(start,goal,t);
            apple.y+=4*t*(1-t)*1.1f;
            draw_apple(apple,t*5,g->gold);
        }
    }
    if (g->grid) DrawGrid(100,1);
}

static Camera3D title_camera(float w, float h) {
    Camera3D cam={{.58f,1.12f,3.1f},{0,1.05f,0},{0,1,0},45,CAMERA_PERSPECTIVE};
    float scale=fminf(w/1280,h/720);
    cam.fovy=2*RAD2DEG*atanf(tanf(22.5f*DEG2RAD)*h/(720*scale));
    Vector3 right=Vector3Normalize(Vector3CrossProduct(Vector3Subtract(cam.target,cam.position),cam.up));
    Vector3 offset=Vector3Scale(right,-1.11f);
    cam.target=Vector3Add(cam.target,offset);
    cam.position=Vector3Add(cam.position,offset);
    return cam;
}

static void marker(const Game *g, Camera3D cam) {
    Vector3 goal=destination(g);
    float distance=Vector3Distance(goal,g->player);
    if (g->drowning || g->return_time>0 || g->offer || distance<2 || g->won || g->demon_time>0 || g->modal!=NONE || g->free_camera || g->flight) return;
    goal.y+=2.45f+.11f*sinf(4*g->time);
    if (Vector3DotProduct(Vector3Subtract(goal,cam.position),Vector3Subtract(cam.target,cam.position))<=0) return;
    Vector2 p=GetWorldToScreen(goal,cam);
    ui_diamond(p.x,p.y,14,UI_INK);
    ui_diamond(p.x,p.y,11,UI_GOLD);
    ui_diamond(p.x,p.y,5,UI_CREAM);
}

// Give every upgrade the production values its effect so clearly merits.
static void ceremony(const Game *g, float w, float h) {
    float t=g->ceremony, scale=fminf(w/1280,h/720);
    if (g->panel_open<=0) return;
    float open=1-(1-g->panel_open)*(1-g->panel_open);
    float x=w*.5f, y=h*.5f-133*scale;
    scale*=open;
    float radius=164*scale;
    DrawRectangle(0,0,w,h,Fade(UI_INK,.62f*open));
    DrawCircleGradient((Vector2){x,y},2.2f*radius,Fade(UI_GOLD,.91f),BLANK);
    for (int i=0;i<18;i++) {
        float a=i*PI/9+t*.22f;
        float r=radius*(i%2 ? 1.18f : 1.5f);
        DrawTriangle((Vector2){x,y},(Vector2){x+r*cosf(a+.13f),y+r*sinf(a+.13f)},
            (Vector2){x+r*cosf(a),y+r*sinf(a)},Fade(UI_CREAM,.19f));
        float distance=(.85f+.18f*sinf(i*2.4f+t*2))*radius;
        ui_diamond(x+cosf(a)*distance,y+sinf(a)*distance,(4+3*cosf(i+t*3))*scale,UI_CREAM);
    }
    DrawRing((Vector2){x,y},radius-2,radius,0,360,90,Fade(UI_GOLD,.55f));
    float fov=2*RAD2DEG*atanf(.55f*h/(720*scale));
    Camera3D cam={{0,0,1.8f},{0,0,0},{0,1,0},fov,CAMERA_PERSPECTIVE};
    double near=rlGetCullDistanceNear(), far=rlGetCullDistanceFar();
    rlSetClipPlanes(.5,10);
    BeginMode3D(cam);
    draw_prize(g->prize,(Vector3){0,.37f,0},t);
    EndMode3D();
    rlSetClipPlanes(near,far);
}

void scene_draw(const Game *g) {
    float w=GetScreenWidth(), h=GetScreenHeight();
    bool title=g->page==TITLE;
    float time=title ? (float)GetTime() : g->time;
    Camera3D cam=title ? title_camera(w,h) : game_camera(g);
    DrawRectangleGradientV(0,0,w,h*.66f,(Color){53,153,242,255},(Color){191,230,238,255});
    DrawRectangle(0,h*.66f-1,w,h*.34f+2,(Color){191,230,238,255});
    BeginMode3D(cam);
    draw_kingdom(cam,time,world_access(g),g->shaking_tree,g->shake);
    if (title) {
        shadow(Vector3Zero(),.5f);
        draw_hero(Vector3Zero(),-2.87f,time,0,0,0,true,true,true,false,0,0,0,0,NULL);
        Vector3 apples[]={{-.58f,.19f,.28f},{-.94f,.19f,.12f},{.68f,.19f,.08f}};
        for (int i=0;i<3;i++) {
            shadow(apples[i],.19f);
            draw_apple(apples[i],i*.4f,false);
        }
    } else scene_play(g,cam,time);
    EndMode3D();
    if (title) return;
    marker(g,cam);
    if (g->modal==REWARD && !g->free_camera) ceremony(g,w,h);
    if (g->demon_time>0 && !g->free_camera) {
        float scale=Clamp(g->demon_time*2,0,1);
        DrawRectangleGradientV(0,0,w,h*.66f,Fade((Color){57,8,83,255},scale*.81f),BLANK);
        Camera3D apparition={{0,0,0},{0,0,-1},{0,1,0},60,CAMERA_PERSPECTIVE};
        BeginMode3D(apparition);
        draw_demon((Vector3){0,.46f,-1.45f},PI,(float)GetTime(),.157f*scale);
        EndMode3D();
    }
}

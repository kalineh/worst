#include "view.h"
#include "adventure.h"
#include "cast.h"
#include "rlgl.h"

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
    bool near=near_point(g->player,pos,4);
    bool walking=actor==GREG && g->escort && !g->rest && near_point(g->player,pos,7);
    if (near && !walking) yaw=atan2f(g->player.x-pos.x,pos.z-g->player.z);
    draw_npc(actor,pos,yaw,g->time,walking,near && (g->modal==TALK || (actor==GREG && g->escort)));
}

static void scene_play(const Game *g, Camera3D cam, float time) {
    for (int i=0; i<g->count;i++) {
        Apple a=g->fruit[i];
        if (!near_point(a.pos,cam.position,37)) continue;
        shadow(a.pos,.18f);
        draw_apple(a.pos,a.roll,false);
    }
    villager(g,GREG,g->greg,g->greg_yaw);
    villager(g,FARMER,landmark(FARM),2.5f);
    villager(g,KING,landmark(CASTLE),PI);
    villager(g,TEACHER,landmark(SWIM),PI);
    if (g->cart) draw_cart(g->wagon,g->wagon_yaw,g->wheel,g->tilt,g->cargo);
    if (!g->gold && !g->relic) {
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
    if (!in_water(g->player.x,g->player.z)) shadow(g->player,.47f);
    if (g->flight) {
        Vector3 p=g->player;
        p.y+=1.4f;
        sparkle(p,time,.58f);
        DrawSphereEx(p,.2f,8,10,UI_CREAM);
    } else if (g->free_camera || !near_point(cam.position,cam.target,.92f)) {
        float bend=fmaxf(sinf(PI*g->bend/.36f),fminf(1,2*g->recovery));
        draw_hero(g->player,g->heading,g->time,g->stride,g->velocity.y,bend,g->pack,g->glove,g->gold,g->pulling);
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
    if (distance<2 || g->won || g->demon_time>0 || g->modal!=NONE || g->free_camera || g->flight) return;
    goal.y+=2.45f+.11f*sinf(4*g->time);
    if (Vector3DotProduct(Vector3Subtract(goal,cam.position),Vector3Subtract(cam.target,cam.position))<=0) return;
    Vector2 p=GetWorldToScreen(goal,cam);
    ui_diamond(p.x,p.y,14,UI_INK);
    ui_diamond(p.x,p.y,11,UI_GOLD);
    ui_diamond(p.x,p.y,5,UI_CREAM);
}

void scene_draw(const Game *g) {
    float w=GetScreenWidth(), h=GetScreenHeight();
    bool title=g->page==TITLE;
    float time=title ? (float)GetTime() : g->time;
    Camera3D cam=title ? title_camera(w,h) : game_camera(g);
    DrawRectangleGradientV(0,0,w,h*.66f,(Color){53,153,242,255},(Color){191,230,238,255});
    DrawRectangle(0,h*.66f-1,w,h*.34f+2,(Color){191,230,238,255});
    BeginMode3D(cam);
    draw_kingdom(cam,time,g->royal,g->shaking_tree,g->shake);
    if (title) {
        shadow(Vector3Zero(),.5f);
        draw_hero(Vector3Zero(),-2.87f,time,0,0,0,true,true,true,false);
        Vector3 apples[]={{-.58f,.19f,.28f},{-.94f,.19f,.12f},{.68f,.19f,.08f}};
        for (int i=0;i<3;i++) {
            shadow(apples[i],.19f);
            draw_apple(apples[i],i*.4f,false);
        }
    } else scene_play(g,cam,time);
    EndMode3D();
    if (title) return;
    marker(g,cam);
    if (g->demon_time>0 && !g->free_camera) {
        float scale=Clamp(g->demon_time*2,0,1);
        DrawRectangleGradientV(0,0,w,h*.66f,Fade((Color){57,8,83,255},scale*.81f),BLANK);
        Camera3D apparition={{0,0,0},{0,0,-1},{0,1,0},60,CAMERA_PERSPECTIVE};
        BeginMode3D(apparition);
        draw_demon((Vector3){0,.48f,-1.45f},PI,(float)GetTime(),.172f*scale);
        EndMode3D();
    }
}

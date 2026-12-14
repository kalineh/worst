#include "adventure.h"
#include "box3d/box3d.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>

void notify(Game *g, Cue sound, const char *format, ...) {
    va_list args;
    va_start(args,format);
    vsnprintf(g->notice,sizeof g->notice,format,args);
    va_end(args);
    g->notice_time=3.2f;
    g->cue=sound;
}

void game_title(Game *g) {
    if (g->page != TITLE) game_save(g);
    if (B3_IS_NON_NULL(g->world)) b3DestroyWorld(g->world);
    memset(&g->autosave,0,sizeof *g - offsetof(Game,autosave));
    g->page=TITLE;
    g->debug=g->graphics=g->free_camera=g->naming=false;
    g->confirm_load=g->confirm_restart=false;
}

void game_start(Game *g) {
    game_title(g);
    g->page=PLAY;
    g->pitch=-.31f;
    g->grounded=true;
    g->breath=-1;
    g->visit=14;
    g->greg=greg_point(0);
    g->greg_yaw=-2;
    g->wagon=(Vector3){20,0,11};
    apples_init(g,false);
    quest_prompt(g);
    notify(g,SILENT,"The Demon King wants 2,000 apples. The kingdom has elected you.");
    g->notice_time=6;
}

void game_escape(Game *g) {
    if (g->debug) g->debug=false;
    else if (g->confirm_restart || g->confirm_load) g->confirm_restart=g->confirm_load=false;
    else if (g->naming) g->naming=false;
    else if (g->graphics) g->graphics=false;
    else if (g->page==PLAY && g->modal==BOOK) g->modal=NONE;
    else if (g->page==PLAY) {
        g->page=PAUSE;
        game_save(g);
    } else if (g->page==PAUSE) g->page=PLAY;
}

static Vector3 direction(const Game *g) {
    Vector3 dir=Vector3Scale(facing(g->yaw),cosf(g->pitch));
    dir.y=sinf(g->pitch);
    return dir;
}

Camera3D game_camera(const Game *g) {
    Camera3D cam={.up={0,1,0},.fovy=g->fov,.projection=CAMERA_PERSPECTIVE};
    if (g->free_camera) {
        cam.position=g->eye;
        cam.target=Vector3Add(g->eye,direction(g));
        return cam;
    }
    cam.target=Vector3Add(g->player,(Vector3){0,1.12f,0});
    Vector3 dir=direction(g);
    if (g->pulling && g->pitch>-.69f) {
        dir=Vector3Scale(facing(g->yaw),cosf(.69f));
        dir.y=-sinf(.69f);
    }
    // Sweep the camera boom against the same terrain and structures as the player.
    float length=g->pulling ? 7.6f : 5.6f;
    for (float d=.45f;d<=length;d+=.14f) {
        Vector3 eye=Vector3Subtract(cam.target,Vector3Scale(dir,d));
        if (camera_blocked(eye,g->royal)) {
            length=fmaxf(.55f,d-.16f);
            break;
        }
    }
    cam.position=Vector3Subtract(cam.target,Vector3Scale(dir,length));
    return cam;
}

void game_free_camera(Game *g) {
    if (g->page!=PLAY) return;
    if (!g->free_camera) g->eye=game_camera(g).position;
    else { g->pitch=-.31f; g->yaw=g->heading; }
    g->free_camera=!g->free_camera;
    g->jump=false;
}

static void move(Game *g, Input input, float dt) {
    const float radius=.38f;
    float turn=input.right*(g->pulling ? -1.48f : 2.38f)*dt;
    if (!g->grounded) turn*=.46f;
    if (g->recovery>0 || g->bend>0) turn*=.25f;
    g->heading+=turn;
    g->yaw+=turn;
    g->orbit-=dt;
    if (g->orbit<=0 && input.forward)
        g->yaw+=atan2f(sinf(g->heading-g->yaw),cosf(g->heading-g->yaw))*dt*4;
    g->sprint=fmaxf(0,g->sprint-dt*.68f);
    float speed=input.forward<0 ? 5.2f : (g->shoes ? 5.1f : 4);
    if (input.forward>0) speed=Lerp(speed,7.6f,g->sprint);
    if (g->gold) speed*=.64f;
    if (g->pulling) speed*=.92f;
    if (g->breath>=0) speed=1.4f;
    if (g->recovery>0 || g->bend>0) speed=0;
    Vector3 dir=facing(g->heading);
    Vector3 desired=Vector3Scale(dir,speed*input.forward);
    float accel=g->grounded ? (input.forward ? 6.3f+g->sprint*5 : 4.8f) : 1.3f;
    if (g->recovery>0) accel=16;
    Vector3 v=g->velocity;
    v.x=Lerp(v.x,desired.x,accel*dt);
    v.z=Lerp(v.z,desired.z,accel*dt);
    if (g->jump && g->grounded && g->recovery<=0 && g->bend<=0 && !g->pulling && g->breath<0) {
        float run=Clamp((Vector3DotProduct(dir,v)-2)/4,0,1);
        v=Vector3ClampValue(v,0,5.8f);
        v.y=5.1f+run*2.55f;
        g->grounded=false;
        g->cue=HOP;
    }
    g->jump=false;
    Vector3 p=g->player;
    if (!blocked(p.x+dt*v.x,p.z,p.y,radius,g->royal)) p.x+=dt*v.x;
    else v.x=0;
    if (!blocked(p.x,p.z+dt*v.z,p.y,radius,g->royal)) p.z+=dt*v.z;
    else v.z=0;
    float floor=ground_y(p.x,p.z);
    v.y-=20*dt;
    p.y+=dt*v.y;
    if (p.y<=floor || (g->grounded && p.y<floor+.16f)) {
        if (!g->grounded && v.y< -2) {
            g->recovery=Clamp(-v.y*.036f,.16f,.94f);
            g->cue=BUMP;
        }
        g->grounded=true;
        p.y=floor;
        v.y=0;
    } else g->grounded=false;
    if (in_water(p.x,p.z) && p.y<=.04f) {
        if (g->breath<0) g->breath=g->swim ? 3 : 0;
        g->breath-=dt;
        p.y=-.58f;
        g->pulling=false;
        if (g->breath<=0) {
            p=g->safe;
            v=Vector3Zero();
            g->breath=-1;
            g->deaths++;
            notify(g,SPLASH,g->deaths==1 ? "Achievement: Water discovered" : "Drownings: %d   |   Apples lost: 0",g->deaths);
        }
    } else {
        g->breath=-1;
        if (g->grounded && (p.z > RIVER_SOUTH+.7f || p.z < RIVER_NORTH-.7f || fabsf(p.x-CROSSING_X)<1.3f))
            g->safe=p;
    }
    g->stride=Vector3DotProduct(v,dir);
    if (g->stride<0 && g->grounded) {
        float previous=g->backwards;
        g->backwards-=dt*g->stride;
        if (previous<1000 && g->backwards>=1000) notify(g,TRIUMPH,"Achievement: Getting somewhere   |   1 km backwards");
    }
    g->player=p;
    g->velocity=v;
}

// Follow the public road between the well and the orchard at precisely walking speed.
static void travel(Game *g,float dt) {
    static const Vector3 road[]={{-6,0,-8},{-13,0,-8},{-13,0,-12},{-17,0,-12},{-19,0,-8},{-29,0,-2}};
    int last=(int)(sizeof road/sizeof *road);
    int index=abs(g->flight)-1;
    Vector3 end=road[index];
    end.y=ground_y(end.x,end.z);
    Vector3 delta=Vector3Subtract(end,g->player);
    g->heading=atan2f(delta.x,-delta.z);
    g->player=Vector3MoveTowards(g->player,end,4*dt);
    g->player.y=ground_y(g->player.x,g->player.z);
    if (near_point(g->player,end,.12f)) {
        g->flight++;
        if (g->flight < -last || g->flight>last || g->flight==0) {
            g->flight=0;
            notify(g,COIN,"Fast travel complete. Thank you for your patience.");
        }
    }
}

void game_update(Game *g, Input input, float dt) {
    if (g->page!=PLAY || g->graphics || g->debug) return;
    dt=Clamp(dt,0,.1f);
    if (!g->free_camera && g->modal!=NONE) {
        modal_input(g,input,dt);
        return;
    }
    g->yaw+=input.look.x*.0025f;
    if (input.look.x) g->orbit=1.3f;
    float pitch=g->pitch-input.look.y*.0025f;
    g->pitch=g->free_camera ? Clamp(pitch,-1.55f,1.55f) : Clamp(pitch,-1.28f,.12f);
    if (g->free_camera) {
        Vector3 side=Vector3Scale(facing(g->yaw+PI/2),input.right);
        Vector3 fly=Vector3Add(side,Vector3Scale(direction(g),input.forward));
        fly.y+=input.rise;
        g->eye=Vector3Add(g->eye,Vector3Scale(Vector3Normalize(fly),dt*(input.fast ? 24 : 6)));
        return;
    }
    if (!g->flight) {
        g->jump|=input.jump;
        if (input.tap) g->sprint=fminf(1,g->sprint+.38f);
        quest_input(g,input);
        if (g->modal!=NONE) { g->jump=false; return; }
    }
    const float tick=1.f/60;
    g->accumulator+=dt;
    while (g->accumulator>=tick) {
        g->accumulator-=tick;
        g->time+=tick;
        g->recovery=fmaxf(0,g->recovery-tick);
        g->bend=fmaxf(0,g->bend-tick);
        g->shake=fmaxf(0,g->shake-tick*1.5f);
        g->notice_time=fmaxf(0,g->notice_time-tick);
        if (g->flight) travel(g,tick);
        else move(g,input,tick);
        cart_step(g,tick,input.right);
        apples_step(g,tick);
        quest_step(g,tick);
        if (g->modal!=NONE) break;
    }
    quest_prompt(g);
}

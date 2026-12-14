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
    g->lesson_delay=10;
    g->greg=greg_point(0);
    g->greg_yaw=-2;
    g->wagon=(Vector3){20,0,11};
    apples_init(g,false);
    quest_prompt(g);
}

void game_escape(Game *g) {
    if (g->debug) g->debug=false;
    else if (g->confirm_restart || g->confirm_load) g->confirm_restart=g->confirm_load=false;
    else if (g->naming) g->naming=false;
    else if (g->graphics) g->graphics=false;
    else if (g->page==PLAY && g->modal==BOOK) { g->modal=NONE; lesson_queue(g,10); }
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

static Camera3D follow_camera(const Game *g) {
    Camera3D cam={.up={0,1,0},.fovy=g->fov,.projection=CAMERA_PERSPECTIVE};
    if (g->free_camera) {
        cam.position=g->eye;
        cam.target=Vector3Add(g->eye,direction(g));
        return cam;
    }
    cam.target=Vector3Add(g->player,(Vector3){0,1.12f,0});
    Vector3 dir=direction(g);
    if (g->pulling && g->pitch>-.48f) {
        dir=Vector3Scale(facing(g->yaw),cosf(.48f));
        dir.y=-sinf(.48f);
    }
    // Sweep the camera boom against the same terrain and structures as the player.
    float length=g->pulling ? 7.6f : 5.6f;
    for (float d=.45f;d<=length;d+=.14f) {
        Vector3 eye=Vector3Subtract(cam.target,Vector3Scale(dir,d));
        if (camera_blocked(eye,world_access(g))) {
            length=fmaxf(.55f,d-.16f);
            break;
        }
    }
    if (g->drowning) cam.target.y=1.12f;
    cam.position=Vector3Subtract(cam.target,Vector3Scale(dir,length));
    return cam;
}

float focus_amount(const Game *g) {
    float t=g->return_time>0 ? g->return_time/.42f : g->focus ? g->dialogue_time/.72f : 0;
    t=Clamp(t,0,1);
    return t*t*(3-2*t);
}

// Put the lens just behind the hero's shoulder, looking across the two faces.
// Check both sides and prefer the shorter move when both views are clear.
void focus_on(Game *g, Vector3 subject) {
    g->focus=true;
    g->subject=subject;
    g->bubble_time=g->demon_time=0;
    g->velocity=Vector3Zero();
    g->stride=0;
    Vector3 axis=Vector3Subtract(subject,g->player);
    axis.y=0;
    float span=Vector3Length(axis);
    axis=span>.01f ? Vector3Normalize(axis) : facing(g->heading);
    span=Clamp(span,1.6f,2.5f);
    g->framed=Vector3Subtract(subject,Vector3Scale(axis,span));
    g->framed.y=g->player.y;
    Vector3 center=Vector3Lerp(g->framed,subject,.5f);
    center.y+=.77f;
    Camera3D start=follow_camera(g);
    Vector3 side={-axis.z,0,axis.x};
    float best=-1e6f;
    for (int i=0;i<6;i++) {
        Vector3 offset=Vector3Scale(side,(i%2 ? -1 : 1)*(2.65f+.32f*span));
        offset=Vector3Add(offset,Vector3Scale(axis,(i/2-1)*1.4f));
        offset.y=.86f;
        float score=-Vector3Distance(Vector3Add(center,offset),start.position)-abs(i/2-1)*.6f;
        for (int k=1;k<=12;k++) {
            Vector3 p=Vector3Add(center,Vector3Scale(offset,k/12.f));
            if (camera_blocked(p,world_access(g))) score-=50;
        }
        if (score>best) {
            best=score;
            g->closeup=(Camera3D){Vector3Add(center,offset),center,{0,1,0},44,CAMERA_PERSPECTIVE};
        }
    }
}

Camera3D game_camera(const Game *g) {
    Camera3D cam=follow_camera(g);
    float t=focus_amount(g);
    if (t<=0 || g->free_camera) return cam;
    cam.position=Vector3Lerp(cam.position,g->closeup.position,t);
    cam.target=Vector3Lerp(cam.target,g->closeup.target,t);
    cam.fovy=Lerp(cam.fovy,g->closeup.fovy,t);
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
    if (g->reject>0) turn=0;
    if (turn && !input.forward && g->grounded && g->still>1) lesson_queue(g,26);
    g->heading+=turn;
    g->yaw+=turn;
    g->orbit-=dt;
    if (g->orbit<=0 && input.forward)
        g->yaw+=atan2f(sinf(g->heading-g->yaw),cosf(g->heading-g->yaw))*dt*4;
    g->sprint=fmaxf(0,g->sprint-dt*.68f);
    float speed=g->shoes ? 5.1f : 4;
    if (input.forward<0) speed=g->tribute>=1500 ? 7.8f : 5.2f;
    if (input.forward>0) speed=Lerp(speed,7.6f,g->sprint);
    if (g->gold) speed*=.64f;
    if (g->pulling) speed*=.92f;
    if (g->breath>=0) speed=1.4f;
    if (g->recovery>0 || g->bend>0 || g->reject>0) speed=0;
    Vector3 dir=facing(g->heading);
    Vector3 desired=Vector3Scale(dir,speed*input.forward);
    float accel=g->grounded ? (input.forward ? 6.3f+g->sprint*5 : 4.8f) : 1.3f;
    if (g->recovery>0) accel=16;
    Vector3 v=g->velocity;
    v.x=Lerp(v.x,desired.x,accel*dt);
    v.z=Lerp(v.z,desired.z,accel*dt);
    if (g->jump && g->grounded && g->recovery<=0 && g->bend<=0 && !g->reject && !g->pulling && g->breath<0) {
        float run=Clamp((Vector3DotProduct(dir,v)-2)/4,0,1);
        v=Vector3ClampValue(v,0,5.8f);
        v.y=5.1f+run*2.55f;
        g->grounded=false;
        g->cue=HOP;
    }
    g->jump=false;
    Vector3 p=g->player;
    if (!blocked(p.x+dt*v.x,p.z,p.y,radius,world_access(g))) p.x+=dt*v.x;
    else v.x=0;
    if (!blocked(p.x,p.z+dt*v.z,p.y,radius,world_access(g))) p.z+=dt*v.z;
    else v.z=0;
    float floor=ground_y(p.x,p.z);
    v.y-=20*dt;
    p.y+=dt*v.y;
    if (p.y<=floor || (g->grounded && p.y<floor+.16f)) {
        if (!g->grounded && v.y< -2) {
            g->recovery=Clamp(-v.y*.036f,.16f,.94f);
            g->cue=BUMP;
            lesson_queue(g,3);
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
            g->drowning=.78f;
            g->deaths++;
            g->notice_time=g->demon_time=0;
            g->cue=SPLASH;
            g->breath=-1;
            v=Vector3Zero();
        }
    } else {
        g->breath=-1;
        if (g->grounded && (p.z > RIVER_SOUTH+.7f || p.z < RIVER_NORTH-.7f || fabsf(p.x)<1.3f))
            g->safe=p;
    }
    g->stride=Vector3DotProduct(v,dir);
    if (g->sprint>.94f && g->stride>6) lesson_queue(g,18);
    if (g->stride<0 && g->grounded) {
        float previous=g->backwards;
        g->backwards-=dt*g->stride;
        if (g->backwards>=6) lesson_queue(g,2);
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
    g->yaw+=atan2f(sinf(g->heading-g->yaw),cosf(g->heading-g->yaw))*dt*3;
    if (near_point(g->player,end,.12f)) {
        g->flight++;
        if (g->flight>last || g->flight==0) {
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
    if (g->return_time>0 && !g->free_camera) {
        g->return_time=fmaxf(0,g->return_time-dt);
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
    if (!g->flight && !g->drowning && !g->reject && !g->offer && !g->pickup) {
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
        if (g->reject>0) {
            g->reject+=tick;
            if (g->reject>=.86f && g->rejected>=0) apple_toss(g);
            if (g->reject>=1) g->reject=0;
        }
        if (g->drowning>0) {
            g->drowning=fmaxf(0,g->drowning-tick);
            g->player.y-=tick*2.6f;
            if (!g->drowning) {
                g->player=g->safe;
                g->grounded=true;
                g->stride=0;
                lesson_queue(g,9);
            }
        } else if (g->flight) travel(g,tick);
        else if (!g->offer && !g->pickup) move(g,input,tick);
        if (!g->offer) cart_step(g,tick,input.right);
        apples_step(g,tick);
        if (!g->drowning && !g->reject) quest_step(g,tick);
        if (g->modal!=NONE) break;
    }
    quest_prompt(g);
}

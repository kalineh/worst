#include "console.h"
#include "adventure.h"
#include "box3d/box3d.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static const float dt=1.f/60;
static const Input use={.use=true};
static void ticks(Game *g,int frames,Input input) {
    for (int i=0;i<frames;i++) game_update(g,input,dt);
}

static void place(Game *g,Vector3 p) {
    g->player=p;
    g->velocity=Vector3Zero();
    g->grounded=true;
    g->bend=g->recovery=0;
}

static void test_game(void) {
    Game g={.fov=70};
    game_start(&g);
    assert(g.page==PLAY && g.count>24 && g.grounded && g.player.y==0);
    game_update(&g,(Input){.jump=true},dt/2);
    game_update(&g,(Input){0},dt/2);
    assert(g.player.y>.05f);
    ticks(&g,33,(Input){0});
    assert(g.grounded && g.recovery>0);
    ticks(&g,20,(Input){0});
    ticks(&g,30,(Input){.right=1});
    assert(g.player.x==0 && g.heading>1);
    ticks(&g,60,(Input){.forward=1});
    assert(g.player.x>2 && g.stride<4.1f);
    ticks(&g,60,(Input){.forward=-1});
    assert(g.stride < -5);
    game_escape(&g);
    float time=g.time;
    g.graphics=true;
    game_escape(&g);
    game_update(&g,(Input){0},dt);
    assert(!g.graphics && g.page==PAUSE && g.time==time);
    game_escape(&g);
    Camera3D follow=game_camera(&g);
    game_free_camera(&g);
    assert(g.eye.y==follow.position.y);
    game_update(&g,(Input){.rise=1},dt);
    assert(g.eye.y>follow.position.y && g.time==time);
    game_start(&g);
    assert(!g.free_camera && g.player.z==0 && g.fov==70 && b3GetWorldCount()==1);
    game_title(&g);
    assert(!b3GetWorldCount());
}

static void test_tutorial(void) {
    Game g={0};
    game_start(&g);
    int before=g.count;
    game_update(&g,use,dt);
    assert(g.bag==1 && g.count==before-1 && g.modal==TUTORIAL);
    ticks(&g,479,(Input){.held=true});
    assert(g.modal==TUTORIAL);
    game_update(&g,(Input){0},dt);
    assert(!g.hold);
    ticks(&g,480,(Input){.held=true});
    assert(g.modal==REVIEW && g.repeat);
    game_update(&g,use,dt);
    assert(g.modal==TUTORIAL);
    ticks(&g,480,(Input){.held=true});
    game_update(&g,(Input){.choice=1},dt);
    game_update(&g,use,dt);
    assert(g.tutorial && g.modal==NONE);
    game_update(&g,(Input){.eat=true},dt);
    assert(g.eaten==1 && g.bag==0);
    game_update(&g,(Input){.journal=true},dt);
    for (int i=0;i<7;i++) game_update(&g,(Input){.choice=-1},dt);
    assert(g.modal==BOOK && g.book_page==0);
    game_escape(&g);
    assert(g.modal==NONE && g.page==PLAY);
    game_title(&g);
}

static void test_quests(void) {
    Game g={0};
    game_start(&g);
    g.bag=12;
    place(&g,(Vector3){0,0,-4});
    game_update(&g,use,dt);
    assert(g.tribute==12 && g.pack && !g.bag && g.modal==REWARD);
    game_update(&g,use,dt);
    place(&g,landmark(FARM));
    game_update(&g,use,dt);
    assert(g.met_farmer && g.modal==TALK);
    game_update(&g,use,dt);
    place(&g,g.greg);
    game_update(&g,use,dt);
    assert(g.escort && g.modal==TALK);
    game_update(&g,use,dt);
    bool rested=false;
    for (int i=0;i<4000 && !g.cart;i++) {
        place(&g,g.greg);
        game_update(&g,(Input){0},dt);
        if (g.rest>0) rested=true;
    }
    assert(rested && g.cart && !g.escort && g.modal==REWARD);
    game_update(&g,use,dt);
    place(&g,landmark(SUMMIT));
    game_update(&g,use,dt);
    assert(g.glove && g.modal==REWARD);
    game_update(&g,use,dt);
    Vector3 tree=tree_pos(0);
    tree.x+=1;
    tree.y=ground_y(tree.x,tree.z);
    place(&g,tree);
    g.bag=13;
    int before=g.count;
    for (int i=0;i<10;i++) { g.shake=0; game_update(&g,use,dt); }
    assert(g.shakes==10 && g.count==before+1);
    place(&g,landmark(RUINS));
    game_update(&g,use,dt);
    assert(g.gold && g.modal==REWARD);
    game_update(&g,use,dt);
    place(&g,(Vector3){0,0,-4});
    game_update(&g,use,dt);
    assert(g.tribute==13 && g.relic && !g.gold && g.bag==13);
    place(&g,landmark(CASTLE));
    game_update(&g,use,dt);
    assert(!g.royal && g.modal==TALK);
    game_update(&g,use,dt);
    g.tribute=50;
    game_update(&g,use,dt);
    assert(g.royal && g.modal==REWARD);
    game_update(&g,use,dt);
    ticks(&g,2,(Input){0});
    assert(g.count>=before+60);
    g.tribute=1999;
    place(&g,(Vector3){0,0,-4});
    game_update(&g,use,dt);
    assert(g.modal==ENDING && g.won && g.tribute==2000);
    game_title(&g);
}

static void test_water_and_travel(void) {
    Game g={0};
    game_start(&g);
    g.bag=6;
    place(&g,(Vector3){-10,0,-28});
    ticks(&g,26,(Input){.forward=1});
    assert(g.deaths==1 && g.bag==6 && g.player.z > -29);
    place(&g,landmark(SWIM));
    game_update(&g,use,dt);
    assert(g.swim);
    game_update(&g,use,dt);
    ticks(&g,170,(Input){.forward=1});
    assert(g.breath>0 && g.deaths==1);
    ticks(&g,60,(Input){.forward=1});
    assert(g.deaths==2 && g.bag==6);
    place(&g,(Vector3){-6,0,-8});
    game_update(&g,use,dt);
    assert(g.compass);
    game_update(&g,use,dt);
    for (int i=0;i<2;i++) {
        game_update(&g,(Input){.travel=true},dt);
        assert(g.flight);
        ticks(&g,600,(Input){0});
        assert(!g.flight && near_point(g.player,landmark(i ? WELL : ORCHARD),2.25f));
    }
    game_title(&g);
}

static void test_cart(void) {
    Game g={0};
    game_start(&g);
    g.cart=true;
    g.wagon=(Vector3){0,0,1.85f};
    g.bag=1;
    game_update(&g,(Input){.hitch=true,.load=true},dt);
    assert(g.pulling && !g.bag && g.cargo==1);
    game_update(&g,(Input){.hitch=true},dt);
    assert(!g.pulling);
    g.cargo=80;
    g.wagon=(Vector3){0,0,-4.25f};
    g.drift=(Vector3){0,0,-8};
    int before=g.count;
    ticks(&g,90,(Input){0});
    assert(g.cargo==0 && g.count==before+80 && fabsf(g.tilt)>1);
    for (int i=0;i<g.count;i++) assert(isfinite(g.fruit[i].pos.y));
    place(&g,(Vector3){0,0,-3.5f});
    game_update(&g,(Input){.hitch=true},dt);
    assert(!g.tilt);
    g.cargo=7;
    game_update(&g,use,dt);
    assert(g.tribute==7 && !g.cargo);
    game_title(&g);
}

static void test_save(void) {
    Game g={0};
    save_setup(&g,"artifacts/save-test");
    game_start(&g);
    g.tribute=321;
    g.glove=g.royal=g.pack=g.tutorial=g.cart=true;
    g.bag=4;
    g.cargo=24;
    g.fruit[2].roll=1.23f;
    game_escape(&g);
    assert(g.has_save);
    manual_save(&g);
    assert(save_rule(&g));
    strcpy(g.save_name,"This save has taken well over thirty six characters!");
    assert(save_rule(&g));
    strcat(g.save_name,"1");
    assert(!save_rule(&g));
    game_escape(&g);
    game_title(&g);
    game_continue(&g);
    assert(g.page==PLAY && g.glove && g.pack && g.royal && g.tribute==321 && g.cart && g.cargo==24);
    assert(g.fruit[2].roll==1.23f && g.bag==4 && g.modal==NONE);
    game_title(&g);
    FILE *f=fopen("artifacts/save-test/autosave.bin","wb");
    assert(f);
    fputs("truncated",f);
    fclose(f);
    game_continue(&g);
    assert(!g.has_save && g.page==TITLE);
}

// Start under the first southern column. Use the actual jump, momentum,
// landing recovery and sprint input to clear all five successive gaps.
static void test_ruins(void) {
    Game g={0};
    game_start(&g);
    place(&g,(Vector3){-9,0,26});
    g.heading=PI/2;
    for (int i=0;i<5;i++) {
        float x=-3+5*i;
        for (int frame=0;frame<130;frame++) {
            Input in={.forward=1,.tap=frame%10==0,.jump=g.player.x>=x-3.65f};
            game_update(&g,in,dt);
            if (!g.grounded) break;
        }
        assert(!g.grounded);
        for (int f=0;f<60 && !g.grounded;f++) game_update(&g,(Input){.forward=1},dt);
        assert(g.grounded && fabsf(g.player.y-(i+1))<.01f);
        ticks(&g,22,(Input){.tap=true});
        assert(g.grounded && fabsf(g.player.y-(i+1))<.01f);
    }
    game_update(&g,use,dt);
    assert(g.gold);
    game_title(&g);
}

static void test_mountain(void) {
    Vector3 p={26,0,-10};
    for (int i=0;i<400;i++) {
        float t=i/400.f, r=9.5f-4*t;
        float x=36-r*cosf(2*PI*t), z=-10-r*sinf(2*PI*t);
        assert(!blocked(x,z,p.y,.38f,false));
        p=(Vector3){x,ground_y(x,z),z};
    }
    assert(p.y==10);
    assert(!blocked(24,-44,0,.38f,true) && blocked(24,-44,0,.38f,false));
    assert(!in_water(-24,-32) && in_water(-11,-32));
}


static void test_console(void) {
    Game g = {0};
    Console c = {0};
    strcpy(c.input, "cam");
    console_complete(&c);
    assert(!strcmp(c.input, "camera."));
    console_complete(&c);
    assert(c.length == 2);
    strcpy(c.input, "new");
    console_complete(&c);
    assert(!strcmp(c.input, "newgame"));
    assert(console_run(&c,&g,c.input) && g.page == PLAY);
    assert(console_run(&c,&g,"camera.free") && g.free_camera);
    assert(console_run(&c,&g,"camera.free") && !g.free_camera && c.count == 2);
    strcpy(c.input, "draft");
    console_history(&c,-1);
    assert(!strcmp(c.input,"camera.free"));
    console_history(&c,1);
    assert(!strcmp(c.input,"draft"));
    assert(!console_run(&c,&g,"bogus"));
    for (int i=0; i<300; i++) console_run(&c,&g,i%2 ? "help" : "debug.grid");
    assert(c.length == LOG_LINES && c.count == HISTORY);
    assert(console_run(&c,&g,"clear") && c.length == 0);
    assert(console_run(&c,&g,"menu title") && g.page == TITLE);
}

int main(void) {
    test_game();
    test_tutorial();
    test_quests();
    test_water_and_travel();
    test_cart();
    test_save();
    test_mountain();
    test_ruins();
    test_console();
    puts("Game and console tests passed.");
}

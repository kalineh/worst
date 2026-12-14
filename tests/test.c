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

static void finish_hold(Game *g) {
    Modal before=g->modal;
    ticks(g,g->focus ? 60 : 15,(Input){0});
    assert(g->panel_open==1 && g->required_hold>0);
    ticks(g,(int)(60*g->required_hold)-1,(Input){.held=true});
    assert(g->modal==before && !g->closing);
    game_update(g,(Input){.held=true},dt);
    assert(g->closing);
    ticks(g,10,(Input){0});
}

static void finish_talk(Game *g) {
    assert(g->modal==TALK);
    finish_hold(g);
    assert(g->modal!=TALK);
    if (g->return_time>0 && g->modal==NONE) ticks(g,26,(Input){0});
}

static void deliver_one(Game *g) {
    int previous=g->tribute;
    game_update(g,use,dt);
    assert(g->offer>0);
    g->miss_side=0; // This helper exercises a successful throw.
    ticks(g,47,use);
    assert(g->tribute==previous);
    ticks(g,2,(Input){0});
    assert(!g->offer && g->tribute==previous+1);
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

static void test_camera(void) {
    Game g={0};
    game_start(&g);
    assert(blocked(-6,1,0,.38f,0));
    assert(!camera_blocked((Vector3){-6,1,1},0));
    assert(!camera_blocked((Vector3){-4.9f,1,-10.8f},0));
    assert(camera_blocked((Vector3){-10,2,5},0));
    place(&g,(Vector3){-6,0,0});
    g.pitch=0;
    game_update(&g,(Input){0},dt);
    assert(fabsf(g.camera_length-5.6f)<.001f);
    // Sweep into a house, then clear it. Return to full length gradually.
    place(&g,(Vector3){-10,0,0});
    game_update(&g,(Input){0},dt);
    assert(fabsf(g.camera_length-(5-.92f*2.2f-.13f))<.002f);
    g.yaw=PI;
    game_update(&g,(Input){0},dt);
    assert(g.camera_length>2.85f && g.camera_length<3.4f);
    ticks(&g,60,(Input){0});
    assert(g.camera_length>5.59f);

    game_start(&g);
    place(&g,(Vector3){-17,ground_y(-17,13),13});
    g.velocity.z=-4;
    g.pitch=0;
    game_update(&g,(Input){.forward=1},dt);
    Camera3D a=game_camera(&g);
    game_update(&g,(Input){.forward=1},dt/2);
    Camera3D b=game_camera(&g);
    game_update(&g,(Input){.forward=1},dt/2);
    Camera3D c=game_camera(&g);
    assert(Vector3Distance(b.target,Vector3Lerp(a.target,c.target,.5f))<.001f);
    assert(a.position.z>b.position.z && b.position.z>c.position.z);
    assert(!camera_blocked(c.position,0));
    assert(g.camera_length>5.59f && c.position.y>c.target.y);
    for (int i=0;i<90;i++) {
        game_update(&g,(Input){.forward=1},dt/2);
        Camera3D view=game_camera(&g);
        assert(Vector3Distance(view.position,c.position)<.06f);
        assert(g.camera_length>5.59f && !camera_blocked(view.position,0));
        c=view;
    }
    game_title(&g);
}

static void test_stamina(void) {
    Game g={0};
    game_start(&g);
    g.heading=g.yaw=PI;
    for (int i=0;i<98;i++) game_update(&g,(Input){.forward=1,.tap=i%10==0},dt);
    assert(g.stride>6 && !g.rest_progress && g.effort>.97f);
    game_update(&g,(Input){.forward=1},dt);
    assert(g.rest_progress && !g.sprint && !g.stride);
    Vector3 stopped=g.player;
    int pants=0;
    for (int i=0;i<107;i++) {
        if (g.cue==PANT) pants++;
        g.cue=SILENT;
        game_update(&g,(Input){.forward=1,.jump=true,.tap=true},dt);
    }
    assert(pants==3);
    assert(g.rest_progress && Vector3Distance(g.player,stopped)<.001f);
    game_update(&g,(Input){0},dt);
    assert(!g.rest_progress && !g.effort);
    ticks(&g,120,(Input){.forward=1});
    assert(g.stride>3 && !g.effort);

    // A full boost with no further taps used to decay one tick too early.
    game_start(&g);
    g.heading=g.yaw=PI;
    ticks(&g,3,(Input){.tap=true});
    ticks(&g,99,(Input){.forward=1});
    assert(g.rest_progress && !g.sprint && g.effort==1);
    game_start(&g);
    g.heading=g.yaw=PI;
    ticks(&g,60,(Input){.forward=1});
    assert(!g.effort);
    for (int i=0;i<120 && !g.rest_progress;i++)
        game_update(&g,(Input){.forward=1,.tap=i%43==0},dt);
    assert(g.rest_progress && g.effort==1);
    game_title(&g);
}

static void test_tutorial(void) {
    Game g={0};
    game_start(&g);
    place(&g,(Vector3){-12,0,-6});
    int before=g.count;
    quest_prompt(&g);
    assert(!strcmp(g.prompt,"E Get"));
    game_update(&g,use,dt);
    assert(g.pickup>0 && !g.bag && g.count==before);
    ticks(&g,41,use);
    assert(!g.bag && g.modal==NONE);
    ticks(&g,2,use);
    assert(g.bag==1 && g.count==before-1 && g.modal==TUTORIAL);
    assert(g.required_hold>=1 && g.required_hold<=8);
    ticks(&g,(int)(60*g.required_hold)-1,(Input){.held=true});
    assert(g.modal==TUTORIAL);
    game_update(&g,(Input){0},dt);
    assert(!g.hold);
    finish_hold(&g);
    assert(g.modal==REVIEW && !g.selected_second && g.backdrop==1);
    ticks(&g,15,(Input){0});
    g.review_mode=REVIEW_ROW;
    bool yes_second=g.yes_second;
    ticks(&g,2,(Input){.choice=1});
    assert(g.selected_second && g.yes_second==yes_second);
    game_update(&g,(Input){.choice=-1},dt);
    assert(!g.selected_second && g.yes_second==yes_second);
    game_update(&g,(Input){.choice=g.repeat_yes==yes_second ? 1 : -1,.use=true,.held=true},dt);
    ticks(&g,35,(Input){.held=true});
    assert(g.modal==TUTORIAL && !g.hold);
    finish_hold(&g);
    assert(g.modal==REVIEW);
    ticks(&g,15,(Input){0});
    g.review_mode=REVIEW_COLUMN;
    game_update(&g,(Input){.choice=1},dt);
    assert(!g.selected_second);
    game_update(&g,(Input){.vertical=1},dt);
    assert(g.selected_second);
    game_update(&g,(Input){.vertical=g.repeat_yes==g.yes_second ? -1 : 1,.use=true},dt);
    ticks(&g,10,(Input){0});
    assert(g.tutorial && g.modal==NONE);
    assert(g.pending_lessons & (1u<<25));
    assert(!strcmp(g.notice,"Got one apple"));
    ticks(&g,660,(Input){0});
    assert(g.modal==NONE && g.lesson_delay>8);
    g.lesson_delay=g.bend=g.notice_time=0;
    game_update(&g,(Input){0},dt);
    assert(g.modal==TUTORIAL && g.lesson_id==16);
    finish_hold(&g);
    ticks(&g,15,(Input){0});
    g.review_mode=REVIEW_COUNT;
    assert(g.repetitions==1);
    game_update(&g,(Input){.choice=1,.use=true},dt);
    ticks(&g,10,(Input){0});
    for (int i=2;i>0;i--) {
        assert(g.modal==TUTORIAL && g.lesson_id==16 && g.repeats_left==i);
        finish_hold(&g);
    }
    assert(g.modal==NONE && !g.repeats_left);
    for (int id=2;id<=LESSON_COUNT;id++) {
        assert(strlen(lesson_title(id))>5 && strlen(lesson_text(id))>200);
        g.lesson_mask=g.pending_lessons=0;
        g.lesson_delay=0;
        lesson_queue(&g,id);
        game_update(&g,(Input){0},dt);
        assert(g.modal==TUTORIAL && g.lesson_id==id && g.required_hold>=1 && g.required_hold<=8);
        finish_hold(&g);
        assert(g.modal==REVIEW && g.reflection>=3 && g.reflection<=6);
        ticks(&g,15,(Input){0});
        if (id==2) g.review_mode=REVIEW_WAIT;
        if (id==3) g.review_mode=REVIEW_COUNT;
        if (g.review_mode==REVIEW_WAIT) {
            float remaining=g.reflection;
            game_update(&g,(Input){.use=true,.held=true},dt);
            assert(fabsf(g.reflection-(remaining+2-dt))<.001f);
            ticks(&g,59,(Input){.held=true});
            assert(fabsf(g.reflection-(remaining+1))<.001f);
            game_update(&g,use,dt);
            ticks(&g,(int)(60*(remaining+3))-2,(Input){0});
            assert(!g.closing);
            ticks(&g,2,(Input){0});
        } else if (g.review_mode==REVIEW_COUNT) {
            game_update(&g,(Input){.choice=-1,.use=true},dt);
        } else {
            int side=g.repeat_yes==g.yes_second ? -1 : 1;
            game_update(&g,(Input){.choice=side,.vertical=side,.use=true},dt);
        }
        assert(g.closing);
        ticks(&g,10,(Input){0});
        assert(g.modal==NONE && (g.lesson_mask & (1u<<id)));
    }
    place(&g,Vector3Zero());
    g.grip=true;
    ticks(&g,30,(Input){.held=true});
    assert(!g.eating && !strcmp(g.prompt,"E Eat"));
    game_update(&g,use,dt);
    assert(g.eating && !g.prompt[0]);
    ticks(&g,94,use);
    assert(!g.eaten && g.bag==1);
    int bites=0;
    for (int i=95;i<300;i++) {
        g.cue=SILENT;
        game_update(&g,(Input){.forward=1,.tap=true,.jump=true,.use=true},dt);
        if (g.cue==CRUNCH) bites++;
        assert(g.eaten==1 && !g.bag && g.grounded && !Vector3LengthSqr(g.player));
    }
    assert(!g.eating && bites==3 && !strcmp(g.notice,"Ate one apple"));
    assert(!strcmp(g.prompt,"J Journal"));
    game_update(&g,use,dt);
    assert(!g.eating);
    game_update(&g,(Input){.journal=true},dt);
    ticks(&g,15,(Input){0});
    for (int i=0;i<7;i++) game_update(&g,(Input){.choice=-1},dt);
    assert(g.modal==BOOK && g.book_page==0);
    game_escape(&g);
    ticks(&g,10,(Input){0});
    assert(g.modal==NONE && g.page==PLAY);
    game_title(&g);
}

static int loose_coins(const Game *g) {
    int n=0;
    for (int i=0;i<COIN_SPOTS;i++) n+=g->coin_piles[i];
    return n;
}

static void test_quests(void) {
    Game g={0};
    game_start(&g);
    g.lesson_mask=~0u;
    g.bag=12;
    place(&g,(Vector3){0,0,-4});
    for (int i=0;i<12;i++) deliver_one(&g);
    assert(g.tribute==12 && !g.pack && !g.bag && g.modal==NONE);
    assert(g.coin_flight>0 && !g.coins && loose_coins(&g)==12);
    ticks(&g,41,(Input){0});
    for (int i=0;i<COIN_SPOTS;i++) {
        place(&g,coin_spot(i));
        game_update(&g,(Input){0},dt);
    }
    assert(g.coins==12 && !loose_coins(&g));
    assert(!strcmp(objective(&g),"Visit the village shop"));
    place(&g,Vector3Add(landmark(STALL),(Vector3){0,0,2}));
    game_update(&g,use,dt);
    ticks(&g,62,(Input){0});
    assert(g.modal==SHOP && g.focus && g.panel_open==1);
    game_update(&g,(Input){.vertical=1},dt);
    game_update(&g,use,dt);
    assert(g.shop_item==SHOES && !g.shoes && g.coins==12 && !g.closing);
    game_update(&g,(Input){.vertical=-1},dt);
    game_update(&g,use,dt);
    ticks(&g,10,(Input){0});
    assert(g.modal==REWARD && g.pack && !g.coins && g.prize==PACK_PRIZE);
    finish_hold(&g);
    assert(g.modal==SHOP);
    ticks(&g,15,(Input){0});
    game_update(&g,use,dt);
    assert(g.modal==SHOP && !g.closing && !g.coins);
    game_escape(&g);
    ticks(&g,36,(Input){0});
    assert(g.modal==NONE && !g.focus && !g.return_time);
    place(&g,landmark(FARM));
    game_update(&g,use,dt);
    assert(g.met_farmer && g.modal==TALK && g.focus);
    Camera3D wide=game_camera(&g);
    game_update(&g,use,dt);
    assert(g.modal==TALK);
    ticks(&g,50,(Input){0});
    assert(game_camera(&g).fovy==44 && Vector3Distance(game_camera(&g).position,wide.position)>1);
    finish_talk(&g);
    place(&g,g.greg);
    game_update(&g,use,dt);
    assert(g.escort && g.modal==TALK);
    finish_talk(&g);
    Vector3 start=g.greg;
    place(&g,Vector3Add(start,(Vector3){-1.26f,0,0}));
    ticks(&g,60,(Input){0});
    assert(greg_excess_cm(&g)==1 && g.greg_warning==1 && g.greg_line==0);
    assert(Vector3Distance(start,g.greg)==0);
    place(&g,Vector3Add(start,(Vector3){-1.25f,0,0}));
    assert(!greg_excess_cm(&g));
    ticks(&g,60,(Input){0});
    assert(!g.greg_warning && fabsf(Vector3Distance(start,g.greg)-.58f)<.001f);
    int stories=0;
    bool rested=false;
    for (int i=0;i<6000 && !g.cart;i++) {
        place(&g,g.greg);
        game_update(&g,(Input){0},dt);
        if (g.bubble_time>0) assert(g.bubble && strlen(g.bubble)>0);
        if (g.modal==TALK) {
            assert(g.required_hold==2 && g.focus);
            finish_talk(&g);
            stories++;
        }
        if (g.rest>0 && !rested) {
            rested=true;
            float rest=g.rest;
            place(&g,Vector3Add(g.greg,(Vector3){0,0,2}));
            ticks(&g,30,(Input){0});
            assert(g.rest==rest && g.greg_warning==1);
        }
    }
    assert(stories>=2 && rested && g.cart && !g.escort && g.modal==REWARD);
    assert(!g.greg_warning && !greg_excess_cm(&g));
    finish_hold(&g);
    place(&g,landmark(SUMMIT));
    game_update(&g,use,dt);
    assert(g.glove && g.modal==REWARD);
    finish_hold(&g);
    while (g.count) apple_remove(&g,0);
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
    finish_hold(&g);
    place(&g,(Vector3){0,0,-4});
    deliver_one(&g);
    assert(g.tribute==13 && g.relic && !g.gold && g.bag==13);
    place(&g,landmark(CASTLE));
    game_update(&g,use,dt);
    assert(!g.royal && g.modal==TALK && strlen(g.message)>230 && g.required_hold==2);
    finish_talk(&g);
    g.tribute=50;
    game_update(&g,use,dt);
    finish_talk(&g);
    assert(g.royal && g.modal==REWARD);
    finish_hold(&g);
    ticks(&g,30,(Input){0});
    assert(g.count>=before+60);
    g.tribute=1999;
    place(&g,(Vector3){0,0,-4});
    deliver_one(&g);
    assert(g.modal==ENDING && g.won && g.tribute==2000);
    finish_hold(&g);
    assert(g.modal==NONE);
    game_title(&g);
}

static void test_water_and_travel(void) {
    Game g={0};
    game_start(&g);
    g.lesson_mask=~0u;
    g.bag=6;
    place(&g,(Vector3){-10,0,-28});
    ticks(&g,26,(Input){.forward=1});
    assert(g.drowning>0 && g.player.y<0);
    ticks(&g,50,(Input){0});
    assert(g.deaths==1 && g.bag==6 && g.player.z > -29);
    place(&g,landmark(SWIM));
    game_update(&g,use,dt);
    assert(g.swim);
    finish_talk(&g);
    finish_hold(&g);
    ticks(&g,27,(Input){0});
    place(&g,(Vector3){-10,0,-28});
    ticks(&g,170,(Input){.forward=1});
    assert(g.breath>0 && g.deaths==1);
    ticks(&g,40,(Input){.forward=1});
    ticks(&g,50,(Input){0});
    assert(g.deaths==2 && g.bag==6);
    place(&g,(Vector3){-6,0,-8});
    game_update(&g,use,dt);
    assert(g.compass);
    finish_hold(&g);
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
    // Step clear of the spilled fruit to offer directly from the cart.
    place(&g,(Vector3){0,0,-8});
    g.cargo=7;
    deliver_one(&g);
    assert(g.tribute==1 && g.cargo==6 && g.coin_flight);
    ticks(&g,42,(Input){0});
    assert(!g.coin_flight && loose_coins(&g)==1);
    assert(g.modal==TUTORIAL && g.lesson_id==5 && g.required_hold==8);
    assert(g.pending_lessons & (1u<<24));
    game_title(&g);
}

static void test_missed_offering(void) {
    Game g={0};
    save_setup(&g,"artifacts/offer-test");
    game_start(&g);
    g.tutorial=true;
    place(&g,(Vector3){0,0,-4});
    int before=g.count;
    g.bag=2;
    game_update(&g,use,dt);
    g.miss_side=1;
    ticks(&g,47,use);
    assert(g.bag==2 && g.count==before && !g.tribute);
    ticks(&g,2,use);
    assert(!g.offer && g.bag==1 && g.count==before+1 && !g.tribute && g.modal==NONE);
    assert(!g.coin_flight && !g.coins && !loose_coins(&g));
    assert(!strcmp(g.notice,"Missed") && g.fruit[before].pos.x<0);
    ticks(&g,160,(Input){0});
    Vector3 p=g.fruit[before].pos;
    assert(p.y<.22f && Vector3Distance(p,landmark(ALTAR))>2);
    Vector3 approach=Vector3Lerp(landmark(ALTAR),p,.8f);
    approach.y=0;
    place(&g,approach);
    game_update(&g,use,dt);
    assert(g.pickup && !g.offer);
    ticks(&g,44,(Input){0});
    assert(g.bag==2 && g.count==before);

    place(&g,(Vector3){0,0,-4});
    g.bag=0;
    g.cart=true;
    g.cargo=1;
    g.wagon=(Vector3){0,0,-2};
    g.tribute=11;
    quest_input(&g,use);
    g.miss_side=-1;
    quest_step(&g,.83f);
    assert(!g.cargo && !g.pack && g.tribute==11 && g.count==before+1);
    assert(g.fruit[before].pos.x>0);
    g.gold=true;
    g.bag=12;
    quest_input(&g,use);
    g.miss_side=1;
    quest_step(&g,.83f);
    assert(!g.gold && !g.relic && g.fallen_gold==g.count && g.bag==12);
    apple_remove(&g,0);
    assert(g.fallen_gold==1);
    game_title(&g);
    game_continue(&g);
    assert(g.fallen_gold==1 && g.tribute==11);
    ticks(&g,160,(Input){0});
    p=g.fruit[0].pos;
    place(&g,(Vector3){p.x,0,p.z});
    game_update(&g,use,dt);
    ticks(&g,44,(Input){0});
    assert(g.gold && !g.relic && !g.fallen_gold && g.bag==12);
    place(&g,(Vector3){0,0,-4});
    deliver_one(&g);
    assert(g.relic && !g.gold && !g.pack && g.tribute==12 && g.bag==12);
    assert(g.coin_flight && loose_coins(&g)==1);
    game_title(&g);
}

static void test_save(void) {
    Game g={0};
    save_setup(&g,"artifacts/save-test");
    game_start(&g);
    g.tribute=321;
    g.coins=61;
    g.grip=true;
    g.coin_piles[4]=3;
    pay_tribute_coin(&g);
    assert(loose_coins(&g)==4);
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
    manual_confirm(&g);
    assert(g.page==PLAY && g.has_manual && !strcmp(g.save_name,g.manual_name));
    g.tribute=400;
    game_title(&g);
    game_continue(&g);
    assert(g.tribute==400);
    game_title(&g);
    game_manual_continue(&g);
    assert(g.tribute==321);
    game_title(&g);
    game_continue(&g);
    assert(!g.decree);
    assert(g.page==PLAY && g.glove && g.pack && g.royal && g.tribute==321 && g.cart && g.cargo==24);
    assert(g.coins==61 && g.grip && !g.licence && loose_coins(&g)==4 && !g.coin_flight);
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
        for (int f=0;f<22;f++) game_update(&g,(Input){.tap=f%11==0},dt);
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
    assert(!blocked(24,-44,0,.38f,OPEN_ORCHARD) && blocked(24,-44,0,.38f,false));
    assert(in_water(-24,-32) && in_water(-11,-32));
    Game g={0};
    game_start(&g);
    place(&g,(Vector3){0,0,-26});
    ticks(&g,90,(Input){.forward=1});
    assert(g.player.z > -29);
    g.lesson_mask=~0u;
    g.tribute=1000;
    assert(!(world_access(&g)&OPEN_BRIDGE));
    place(&g,landmark(KEEPER));
    game_update(&g,use,dt);
    finish_talk(&g);
    assert(g.bridge_stage==LETTER_WAITING);
    place(&g,Vector3Add(landmark(MILL),(Vector3){0,0,1}));
    game_update(&g,use,dt);
    finish_talk(&g);
    assert(g.bridge_stage==LETTER_WAITING && g.letter_motion);
    ticks(&g,82,(Input){0});
    assert(!g.letter_motion && g.bridge_stage==LETTER_HELD && !strcmp(g.prompt,"E Put down"));

    // Walk the roads from the mill to Bert, including the gap in the fence.
    const Vector2 road[]={{-35,19},{-33,17},{-34,13},{-34,5},{-29,-2},{-19,-8},
                          {-17,-12},{-13,-12},{-13,-8},{0,-8},{0,-25.5f}};
    for (size_t i=0;i<sizeof road/sizeof *road;i++) {
        Vector3 end={road[i].x,ground_y(road[i].x,road[i].y),road[i].y};
        g.heading=atan2f(end.x-g.player.x,g.player.z-end.z);
        for (int n=0;n<1200 && !near_point(g.player,end,.22f);n++)
            game_update(&g,(Input){.forward=1},dt);
        assert(near_point(g.player,end,.22f));
    }
    assert(!strcmp(g.prompt,"E Deliver"));
    game_update(&g,use,dt);
    finish_talk(&g);
    assert(world_access(&g)&OPEN_BRIDGE);
    g.heading=0;
    place(&g,(Vector3){0,0,-26});
    ticks(&g,180,(Input){.forward=1});
    assert(g.player.z < -35 && !g.deaths);
    game_title(&g);
}


static void test_letter(void) {
    Game g={0};
    save_setup(&g,"artifacts/letter-test");
    game_start(&g);
    g.lesson_mask=~0u;
    g.cart=g.compass=g.grip=g.shoes=g.reverse_shoes=g.tutorial=true;
    g.bridge_stage=LETTER_HELD;
    g.bag=2;
    place(&g,landmark(ORCHARD));
    g.wagon=Vector3Add(g.player,(Vector3){0,0,2});
    game_update(&g,(Input){.hitch=true,.travel=true,.load=true},dt);
    assert(!g.pulling && !g.flight && !g.cargo && g.bag==2);
    ticks(&g,60,(Input){.forward=1,.tap=true,.jump=true,.held=true});
    assert(g.grounded && !g.sprint && g.stride>1 && g.stride<1.2f && g.bridge_stage==LETTER_HELD);
    ticks(&g,60,(Input){.forward=-1,.jump=true});
    assert(g.grounded && g.stride< -1.3f && g.stride> -1.4f);
    place(&g,(Vector3){-8,0,-28.8f});
    game_update(&g,use,dt);
    assert(g.letter_motion && g.bridge_stage==LETTER_HELD && !in_water(g.letter_pos.x,g.letter_pos.z));
    Vector3 dropped=g.letter_pos;
    ticks(&g,50,(Input){.held=true});
    assert(!g.letter_motion && !strncmp(g.prompt,"E Lift",6));
    place(&g,landmark(KEEPER));
    game_update(&g,use,dt);
    finish_talk(&g);
    assert(!(world_access(&g)&OPEN_BRIDGE) && near_point(destination(&g),dropped,.01f));
    game_title(&g);
    game_continue(&g);
    assert(g.bridge_stage==LETTER_DOWN && near_point(g.letter_pos,dropped,.01f));
    place(&g,dropped);
    game_update(&g,use,dt);
    ticks(&g,82,(Input){.held=true});
    assert(!g.letter_motion && g.bridge_stage==LETTER_HELD);
    game_title(&g);
    game_continue(&g);
    assert(g.bridge_stage==LETTER_HELD && near_point(destination(&g),landmark(KEEPER),.01f));
    game_title(&g);
}

static void test_milestones(void) {
    Game g={0};
    game_start(&g);
    g.tutorial=g.cart=true;
    g.coins=g.tribute=1500;
    assert(buy_upgrade(&g,BACKPACK) && buy_upgrade(&g,SHOES));
    assert(!buy_upgrade(&g,SHOES) && g.coins==1464);
    place(&g,(Vector3){-12,0,-6});
    g.wagon=(Vector3){-12,0,-4.15f};
    game_update(&g,(Input){.held=true},dt);
    assert(!g.bag);
    assert(buy_upgrade(&g,GRIP) && g.coins==1264);
    ticks(&g,44,(Input){.held=true});
    assert(g.bag==1);
    ticks(&g,24,(Input){.loading=true});
    assert(!g.cargo);
    assert(buy_upgrade(&g,LICENCE) && g.coins==1014);
    game_update(&g,(Input){.loading=true},dt);
    assert(g.cargo==1 && !g.bag);
    assert(buy_upgrade(&g,REVERSE_SHOES) && g.coins==14);
    place(&g,Vector3Zero());
    ticks(&g,60,(Input){.forward=-1});
    assert(g.stride < -7.5f);
    game_title(&g);
}

// Run an entire tribute on foot. Skip the walking between pickup points, but
// use the regular interaction, inventory, regrowth and delivery functions.
static void test_tribute(void) {
    Game g={0};
    game_start(&g);
    g.tutorial=true;
    g.lesson_mask=~0u;
    int picked=0;
    for (int crop=0;crop<120 && !g.won;crop++) {
        int supply=g.count;
        while (supply-- && !g.won) {
            int i=g.count-1;
            assert(i>=0);
            Vector3 p=g.fruit[i].pos;
            p.y=ground_y(p.x,p.z);
            place(&g,p);
            int bag=g.bag;
            quest_input(&g,use);
            if (g.pickup) quest_step(&g,.73f);
            if (g.modal!=NONE) finish_hold(&g);
            if (g.bag==bag+1) picked++;
            else {
                // This spot is occupied by a villager. Reach in from the side.
                place(&g,(Vector3){p.x-1.45f,p.y,p.z});
                quest_input(&g,use);
                if (g.pickup) quest_step(&g,.73f);
                if (g.modal!=NONE) finish_hold(&g);
                if (g.bag==bag+1) picked++;
                else break;
            }
            if (g.bag==12+g.pack || picked==GOAL) {
                place(&g,(Vector3){0,0,-4});
                while (g.bag && !g.won) {
                    quest_input(&g,use);
                    assert(g.offer>0);
                    bool miss=g.miss_side!=0;
                    quest_step(&g,.83f);
                    if (miss) {
                        // Recover the same missed apple and retry the offering.
                        int dropped=g.count-1;
                        for (int f=0;f<75;f++) apples_step(&g,dt);
                        Vector3 loose=g.fruit[dropped].pos;
                        place(&g,(Vector3){loose.x,0,loose.z});
                        quest_input(&g,use);
                        assert(g.pickup && g.picked==dropped);
                        quest_step(&g,.73f);
                        place(&g,(Vector3){0,0,-4});
                    }
                    if (g.modal==REWARD || g.modal==TALK) finish_hold(&g);
                }
                assert(g.tribute==picked);
            }
        }
        g.harvest=0;
        apples_step(&g,dt);
    }
    assert(g.won && g.modal==ENDING && g.tribute==GOAL && picked==GOAL);
    assert(g.coins+loose_coins(&g)==GOAL && !g.pack && !g.shoes);
    game_title(&g);
}

static void test_square(void) {
    Game g={0};
    game_start(&g);
    for (int i=0;i<g.count;i++) assert(Vector3Distance(g.fruit[i].pos,landmark(ALTAR))>8);
    place(&g,(Vector3){0,0,-4});
    game_update(&g,use,dt);
    assert(g.modal==NONE && !g.offer);
    place(&g,(Vector3){-1.2f,0,-1.5f});
    game_update(&g,use,dt);
    assert(!g.decree && g.announcing && g.modal==TALK && g.focus && !strcmp(g.speaker,"Oswald"));
    ticks(&g,60,(Input){0});
    game_update(&g,use,dt);
    assert(g.announcing && g.required_hold==.5f);
    ticks(&g,15,(Input){.held=true});
    game_update(&g,(Input){0},dt);
    assert(!g.hold);
    finish_hold(&g);
    assert(!g.decree && !g.announcing && g.modal==TALK && g.required_hold==2);
    assert(!strstr(g.message,"orchard"));
    finish_talk(&g);
    assert(g.decree);
    place(&g,(Vector3){-12,0,-6});
    g.bag=12;
    int count=g.count;
    game_update(&g,use,dt);
    assert(g.reject && !strcmp(g.notice,"Bag is full"));
    int index=g.rejected;
    Vector3 p=g.fruit[index].pos;
    ticks(&g,90,(Input){0});
    assert(g.reject && g.rejected==index);
    ticks(&g,6,(Input){0});
    assert(g.rejected==-1 && g.reject);
    assert(g.fruit[index].velocity.z < -1.8f && g.fruit[index].velocity.z > -2.1f);
    ticks(&g,75,(Input){0});
    assert(!g.reject && g.bag==12 && g.count==count && Vector3Distance(p,g.fruit[index].pos)>1);
    game_title(&g);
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
    test_camera();
    test_stamina();
    test_square();
    test_tutorial();
    test_quests();
    test_water_and_travel();
    test_cart();
    test_missed_offering();
    test_save();
    test_mountain();
    test_ruins();
    test_tribute();
    test_letter();
    test_milestones();
    test_console();
    puts("Game and console tests passed.");
}

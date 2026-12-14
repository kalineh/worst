#include "console.h"
#include "box3d/box3d.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_game(void) {
    Game g = {.fov = 70};
    const float dt = 1.f/60;
    assert(g.page == TITLE);
    game_start(&g);
    for (int i = 0; i < 90; i++) game_update(&g, (Input){0}, dt);
    assert(fabsf(g.player.y - .75f) < .02f);
    game_update(&g, (Input){.jump=true}, dt/2);
    game_update(&g, (Input){0}, dt/2);
    assert(g.player.y > .8f);
    for (int i = 0; i < 90; i++) game_update(&g, (Input){0}, dt);
    assert(fabsf(g.player.y - .75f) < .02f);
    game_update(&g, (Input){.forward=1}, dt);
    assert(g.player.z < 0);
    game_escape(&g);
    float time = g.time;
    g.graphics = true;
    game_escape(&g);
    game_update(&g, (Input){0}, dt);
    assert(!g.graphics && g.page == PAUSE && g.time == time);
    game_escape(&g);
    Camera3D follow = game_camera(&g);
    game_free_camera(&g);
    assert(g.eye.y == follow.position.y);
    game_update(&g, (Input){.rise=1}, dt);
    assert(g.eye.y > follow.position.y && g.time == time);
    game_free_camera(&g);
    game_start(&g);
    assert(!g.free_camera && g.player.z == 0 && g.fov == 70 && b3GetWorldCount() == 1);
    for (int i = 0; i < 150; i++) game_update(&g, (Input){.right=1}, dt);
    assert(g.time < 1 && g.player.y > 0); // Walked off the edge and respawned.
    game_title(&g);
    assert(!b3GetWorldCount());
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
    test_console();
    puts("Game and console tests passed.");
}

#include "gui.h"
#include "view.h"
#include "adventure.h"
#include "sound.h"
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

static void shortcuts(Game *g, Console *c) {
    if (IsKeyPressed(KEY_GRAVE)) {
        bool full = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        bool repeat = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if (repeat) {
            if (c->count) console_run(c, g, c->history[c->count-1]);
        } else {
            c->open = !c->open || c->full != full;
            c->full = full;
            c->focus = c->open;
        }
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (c->open) c->open = false;
        else game_escape(g);
    }
    if (c->open) return;
    if (IsKeyPressed(KEY_F3)) g->profiler = !g->profiler;
    if (IsKeyPressed(KEY_F4) && !IsKeyDown(KEY_LEFT_ALT) && !IsKeyDown(KEY_RIGHT_ALT)) game_free_camera(g);
    if (IsKeyPressed(KEY_F6)) g->debug = !g->debug;
}

static Input controls(void) {
    return (Input){
        .right = IsKeyDown(KEY_D) - IsKeyDown(KEY_A),
        .forward = IsKeyDown(KEY_W) - IsKeyDown(KEY_S),
        .rise = IsKeyDown(KEY_E) - IsKeyDown(KEY_Q),
        .look = GetMouseDelta(),
        .use = IsKeyPressed(KEY_E),
        .held = IsKeyDown(KEY_E),
        .tap = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT),
        .journal = IsKeyPressed(KEY_J),
        .loading = IsKeyDown(KEY_Q),
        .load = IsKeyPressed(KEY_Q),
        .hitch = IsKeyPressed(KEY_R),
        .travel = IsKeyPressed(KEY_T),
        .choice = (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) - (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)),
        .vertical = (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) - (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)),
        .jump = IsKeyPressed(KEY_SPACE),
        .fast = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)
    };
}

static void apply_graphics(const Game *g) {
    if (g->borderless != IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE)) ToggleBorderlessWindowed();
    if (g->vsync != IsWindowState(FLAG_VSYNC_HINT)) {
        if (g->vsync) SetWindowState(FLAG_VSYNC_HINT);
        else ClearWindowState(FLAG_VSYNC_HINT);
    }
    SetTargetFPS(g->fps);
}

// Capture the second frame of each view so ImGui has completed its layout pass.
static const char *capture_view(int index, Game *g, Console *c) {
    switch (index) {
        case 0: return "title";
        case 1: game_start(g); return "play";
        case 2: game_escape(g); return "pause";
        case 3: g->graphics = true; return "graphics";
        case 4:
            game_start(g);
            g->debug = g->profiler = true;
            return "tools";
        case 5:
            c->open = c->focus = true;
            console_run(c, g, "help");
            return "console";
        case 6:
            c->open = g->profiler = g->debug = false;
            g->player=(Vector3){-12,0,-6};
            game_update(g,(Input){.use=true},1.f/60);
            for (int i=0;i<8;i++) game_update(g,(Input){0},.1f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "tutorial";
        case 7:
            game_start(g);
            game_update(g,(Input){.journal=true},1.f/60);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "journal";
        case 8:
            game_start(g);
            g->visit=g->notice_time=0;
            game_update(g,(Input){0},.05f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "demon";
        case 9:
            game_start(g);
            g->cart=g->pulling=g->pack=true;
            g->cargo=80;
            g->wagon=(Vector3){0,0,1.85f};
            quest_prompt(g);
            return "cart";
        case 10:
            game_start(g);
            g->player=Vector3Add(g->greg,(Vector3){-1,0,1.8f});
            g->yaw=g->heading=.6f;
            game_update(g,(Input){0},.05f);
            return "greg";
        case 11:
            game_start(g);
            g->player=landmark(ORCHARD);
            g->yaw=g->heading=-1.3f;
            game_update(g,(Input){0},.05f);
            return "orchard";
        case 12:
            game_start(g);
            g->player=landmark(SUMMIT);
            g->player.x-=2;
            g->yaw=g->heading=-1.7f;
            g->pitch=-.4f;
            quest_prompt(g);
            return "mountain";
        case 13:
            game_start(g);
            g->player=(Vector3){-7,0,26};
            g->yaw=g->heading=1.57f;
            quest_prompt(g);
            return "ruins";
        case 14:
            game_start(g);
            g->player=(Vector3){2,0,-47};
            quest_prompt(g);
            return "castle";
        case 15:
            game_start(g);
            g->player=landmark(SUMMIT);
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "power-glove";
        case 16:
            game_start(g);
            g->player=Vector3Add(landmark(STALL),(Vector3){0,0,2});
            g->coins=g->tribute=12;
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<5;i++) game_update(g,(Input){0},.1f);
            return "backpack";
        case 17:
            game_start(g);
            g->player=(Vector3){0,0,-4};
            g->bag=1;
            g->tribute=1999;
            game_update(g,(Input){.use=true},.05f);
            g->miss_side=0;
            for (int i=0;i<8;i++) game_update(g,(Input){0},.1f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "ending";
        case 18:
            game_start(g);
            g->cart=g->pack=g->met_farmer=true;
            g->wagon=(Vector3){0,0,-4.25f};
            g->cargo=80;
            g->drift=(Vector3){0,0,-8};
            for (int i=0;i<21;i++) game_update(g,(Input){0},1.f/60);
            return "spill";
        case 19:
            game_start(g);
            g->player=(Vector3){0,0,-26};
            g->notice_time=0;
            quest_prompt(g);
            return "closed";
        case 20:
            g->bridge_stage=BRIDGE_OPEN;
            g->tribute=1000;
            g->cart=g->relic=g->royal=g->met_farmer=g->pack=g->compass=g->swim=g->glove=true;
            quest_prompt(g);
            return "reopened";
        case 21:
            g->player=(Vector3){24,0,-45};
            g->pitch=-.45f;
            g->harvest=0;
            game_update(g,(Input){0},.05f);
            return "royal";
        case 22:
            game_start(g);
            g->player=(Vector3){0,0,-25.5f};
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<13;i++) game_update(g,(Input){0},.1f);
            return "keeper";
        case 23:
            game_start(g);
            g->player=Vector3Add(g->greg,(Vector3){0,0,1.2f});
            g->escort=true;
            g->greg_step=1;
            g->greg_line=3;
            game_update(g,(Input){0},.1f);
            for (int i=0;i<18;i++) game_update(g,(Input){.held=true},.1f);
            return "story";
        case 24:
            game_start(g);
            g->player=Vector3Add(g->greg,(Vector3){-1,0,.5f});
            g->escort=true;
            g->greg_step=1;
            g->notice_time=0;
            game_update(g,(Input){0},.1f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "bubble";
        case 25:
            game_start(g);
            g->player=(Vector3){0,0,-4};
            g->bag=3;
            g->notice_time=0;
            game_update(g,(Input){.use=true},.06f);
            g->miss_side=0;
            for (int i=0;i<5;i++) game_update(g,(Input){0},.1f);
            return "offer";
        case 26:
            game_start(g);
            g->player=(Vector3){-1,0,-.4f};
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<12;i++) game_update(g,(Input){0},.1f);
            return "crier";
        case 27:
            for (int i=0;i<5;i++) game_update(g,(Input){.held=true},.1f);
            for (int i=0;i<5;i++) game_update(g,(Input){0},.1f);
            for (int i=0;i<10;i++) game_update(g,(Input){.held=true},.1f);
            return "decree";
        case 28:
            game_start(g);
            g->player=(Vector3){-12,0,-6};
            g->yaw=PI;
            g->bag=12;
            game_update(g,(Input){.use=true},.06f);
            for (int i=0;i<8;i++) game_update(g,(Input){0},.1f);
            return "full";
        case 29:
            game_start(g);
            g->player=(Vector3){-12,0,-29.3f};
            g->notice_time=0;
            game_update(g,(Input){0},.1f);
            game_update(g,(Input){0},.1f);
            return "drown";
        case 30:
            game_start(g);
            g->lesson_delay=0;
            g->still=2;
            game_update(g,(Input){.right=1},.05f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            return "turning";
        case 31:
            for (int i=0;i<85 && g->modal==TUTORIAL;i++) game_update(g,(Input){.held=true},.1f);
            for (int i=0;i<3;i++) game_update(g,(Input){0},.1f);
            g->review_mode=REVIEW_ROW;
            g->yes_second=false;
            return "review-yes";
        case 32:
            g->yes_second=true;
            return "review-no";
        case 33:
            g->review_mode=REVIEW_COLUMN;
            return "review-column";
        case 34:
            g->review_mode=REVIEW_WAIT;
            game_update(g,(Input){0},.1f);
            return "review-wait";
        case 35:
            g->review_mode=REVIEW_COUNT;
            return "review-count";
        case 36:
            game_start(g);
            g->heading=PI;
            g->yaw=.9f;
            g->orbit=4;
            for (int i=0;i<150;i++)
                game_update(g,(Input){.forward=1,.tap=i%10==0},1.f/60);
            return "exhausted";
        case 37:
            game_start(g);
            g->player=(Vector3){0,0,-4};
            g->bag=2;
            game_update(g,(Input){.use=true},.05f);
            g->miss_side=1;
            for (int i=0;i<12;i++) game_update(g,(Input){0},.1f);
            return "miss";
        case 38:
            for (int i=0;i<15;i++) game_update(g,(Input){0},.1f);
            return "miss-landed";
        case 39:
            game_start(g);
            g->player=(Vector3){0,0,-4};
            g->bag=3;
            g->tribute=5;
            game_update(g,(Input){.use=true},.05f);
            g->miss_side=0;
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            return "payout";
        case 40:
            for (int i=0;i<8;i++) game_update(g,(Input){0},.1f);
            return "coin";
        case 41:
            game_start(g);
            g->player=Vector3Add(landmark(STALL),(Vector3){0,0,2.2f});
            g->coins=g->tribute=36;
            quest_prompt(g);
            return "stall";
        case 42:
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            return "shop";
        case 43:
            game_update(g,(Input){.vertical=1},.05f);
            game_update(g,(Input){.vertical=1},.05f);
            return "shop-short";
        case 44:
            game_start(g);
            g->bridge_stage=LETTER_WAITING;
            g->player=Vector3Add(landmark(MILL),(Vector3){1.15f,0,1.25f});
            g->yaw=g->heading=-.68f;
            quest_prompt(g);
            return "post";
        case 45:
            g->bridge_stage=LETTER_HELD;
            g->player=(Vector3){0,0,-18};
            g->yaw=g->heading=0;
            for (int i=0;i<38;i++) game_update(g,(Input){.forward=1},1.f/60);
            return "letter";
        case 46:
            g->yaw=PI+.15f;
            g->glove=g->pack=true;
            return "letter-front";
        case 47:
            g->yaw=1;
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<9;i++) game_update(g,(Input){0},.1f);
            return "letter-down";
        case 48:
            game_start(g);
            g->player=(Vector3){0,0,-25.5f};
            g->bridge_stage=LETTER_HELD;
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            return "deliver";
        case 49:
            game_start(g);
            g->escort=true;
            g->greg_step=1;
            g->player=Vector3Add(g->greg,(Vector3){-1.26f,0,0});
            game_update(g,(Input){0},.1f);
            game_update(g,(Input){0},.1f);
            return "too-far";
        case 50:
            game_start(g);
            g->tutorial=true;
            g->player=(Vector3){-12,0,-6};
            quest_prompt(g);
            return "get";
        case 51:
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<8;i++) game_update(g,(Input){0},.1f);
            return "eat";
        case 52:
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            return "seated";
        case 53:
            for (int i=0;i<5;i++) game_update(g,(Input){0},.1f);
            return "bite";
        case 54:
            game_start(g);
            g->player=(Vector3){2,0,-51};
            game_update(g,(Input){.use=true},.05f);
            for (int i=0;i<11;i++) game_update(g,(Input){0},.1f);
            return "monarch";
        case 55:
            game_start(g);
            g->heading=g->yaw=PI;
            for (int i=0;i<41;i++) game_update(g,(Input){.forward=1,.tap=i%12==0},1.f/60);
            return "stamina";
        case 56:
            game_title(g);
            g->demo=true;
            return "demo";
        case 57:
            game_title(g);
            c->open = g->profiler = false;
            SetWindowSize(800, 600);
            return "title-small";
        default: return NULL;
    }
}

int main(int argc, char **argv) {
    bool capture = argc == 2 && !strcmp(argv[1], "--capture");
    bool start = argc == 2 && !strcmp(argv[1], "--new-game");
    bool demo = argc == 2 && !strcmp(argv[1], "--demo");
    bool replay = argc == 2 && !strcmp(argv[1], "--replay");
    if (argc > 1 && !start && !capture && !demo && !replay) return 2;
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | ((capture || replay) ? FLAG_WINDOW_HIDDEN : 0));
    InitWindow(1280,720,"The Worst Game in the World");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(800,450);
    SetExitKey(KEY_NULL);
    ChangeDirectory(GetApplicationDirectory());
    kingdom_init();
    menu_init();
    gui_init();
    Game game = {.fps = 120, .fov = 60};
    Console console = {0};
    Profile profile = {0};
    console_log(&console, INFO, "The Worst Game in the World   |   help lists commands");
    game.demo=demo;
    char folder[960];
    if (!capture && !replay) {
        sound_init();
        const char *base=getenv("LOCALAPPDATA");
        if (base && strlen(base)<900) {
            snprintf(folder,sizeof folder,"%s/TheWorstGame",base);
            save_setup(&game,folder);
        }
    }
    if (start || replay) game_start(&game);
    if (replay) SetTargetFPS(60);
    bool locked = false;
    int status = 0;
    const char *view = NULL;
    for (int frame = 0; !game.quit && !WindowShouldClose(); frame++) {
        double begin = GetTime();
        if (capture) {
            if (frame % 2 == 0) view = capture_view(frame/2, &game, &console);
            if (!view) break;
        } else if (replay) {
            if (frame==3210) break;
            Input in = {.forward=frame<240 ? 1 : -1, .right=frame<45 || (frame>135 && frame<185),
                        .tap=frame%12==0, .jump=frame==73 || frame==202};
            if (frame==420) {
                game_start(&game);
                game.player=(Vector3){0,0,-25.5f};
            }
            if (frame>=420) in=(Input){.use=frame==423,.held=frame>=489 && frame<520};
            if (frame==548) {
                game_start(&game);
                game.player=(Vector3){-12,0,-6};
                game.yaw=PI;
                game.bag=12;
                in.use=true;
            }
            if (frame==750) {
                game_start(&game);
                game.player=(Vector3){0,0,-4};
                game.bag=2;
                in.use=true;
            }
            if (frame==840) {
                game_start(&game);
                game.player=(Vector3){-12,0,-6};
                game.yaw=1.1f;
                game.tutorial=true;
                in.use=true;
            }
            if (frame==930) {
                game_start(&game);
                game.heading=game.yaw=PI;
            }
            if (frame>=930 && frame<1140) {
                in=(Input){.forward=1,.tap=frame%10==0};
                if (frame>=1040 && frame<1100) in.look.x=16;
            }
            if (frame==1140) {
                game_start(&game);
                game.player=(Vector3){-17,ground_y(-17,13),13};
                game.pitch=0;
            }
            if (frame>=1140) in=(Input){.forward=1};
            if (frame==1290) {
                game_start(&game);
                tutorial_open(&game);
                game.required_hold=1;
            }
            if (frame>=1290) in=(Input){.held=frame>=1310 && frame<1370,.use=frame==1420,.choice=-1};
            if (frame==1460) {
                game_start(&game);
                game.player=(Vector3){0,0,-4};
                game.bag=2;
            }
            if (frame>=1460) in=(Input){.use=frame==1460};
            if (frame==1640) {
                game_start(&game);
                game.player=(Vector3){0,0,-4};
                game.tribute=game.coins=11;
                game.bag=1;
                in.use=true;
            }
            if (frame==1730) {
                Vector3 d=Vector3Subtract(coin_spot(game.coin_slot),game.player);
                game.heading=atan2f(d.x,-d.z);
                game.orbit=2;
            }
            if (frame>=1730 && frame<1765) in.forward=1;
            if (frame==1810) {
                game.player=Vector3Add(landmark(STALL),(Vector3){0,0,2.2f});
                game.heading=game.yaw=0;
                game.velocity=Vector3Zero();
                in.use=true;
            }
            if (frame==1890) in.use=true;
            if (frame>=1950 && frame<1990) in.held=true;
            if (frame==2040) {
                game_start(&game);
                game.bridge_stage=LETTER_WAITING;
                game.player=Vector3Add(landmark(MILL),(Vector3){1.15f,0,1.25f});
                game.yaw=game.heading=-.68f;
                game.lesson_mask=~0u;
            }
            if (frame>=2040) {
                in=(Input){.use=frame==2050 || frame==2290 || frame==2370,
                           .held=frame>=2070 && frame<2105, .right=frame>=2185 && frame<2250,
                           .forward=frame>=2230 && frame<2290};
                if (frame>=2250 && frame<2290) in.look.x=32;
                if (frame>=2455) in.forward=1;
            }
            if (frame==2520) {
                game_start(&game);
                game.escort=true;
                game.greg_step=1;
                game.player=Vector3Add(game.greg,(Vector3){-1,0,.45f});
                game.heading=PI;
                game.orbit=6;
            }
            if (frame>=2520) in=(Input){.forward=frame>=2730 && frame<2748};
            if (frame==2820) {
                game_start(&game);
                game.tutorial=game.pack=true;
                game.player=(Vector3){-12,0,-6};
            }
            if (frame>=2820) in=(Input){.use=frame==2830 || frame==2890};
            game_update(&game,in,1.f/60);
            if (frame==750 || frame==1640) game.miss_side=0;
            if (frame==1460) game.miss_side=-1;
            if (frame>=1290 && game.modal==REVIEW) game.review_mode=REVIEW_COUNT;
        } else {
            apply_graphics(&game);
            if (game.naming && !IsKeyPressed(KEY_ESCAPE)) save_input(&game);
            else shortcuts(&game, &console);
        }
        bool playing = !capture && !replay && game.page == PLAY && !console.open && !game.graphics && !game.debug && IsWindowFocused();
        if (playing != locked) {
            if (playing) DisableCursor();
            else EnableCursor();
            locked = playing;
        } else if (playing) game_update(&game, controls(), GetFrameTime());

        save_update(&game,GetFrameTime());
        sound_update(&game);
        double scene = GetTime();
        BeginDrawing();
        ClearBackground(BLACK);
        scene_draw(&game);
        double ui = GetTime();
        menu_draw(&game, !capture && !replay && !console.open && !game.debug);
        gui_draw(&game, &console, &profile);
        profile.update_ms = (scene-begin)*1000;
        profile.scene_ms = (ui-scene)*1000;
        profile.ui_ms = (GetTime()-ui)*1000;
        profile.frame[profile.next] = GetFrameTime()*1000;
        profile.next = (profile.next+1)%180;
        if ((capture && frame % 2) || (replay && frame%(frame>=1290 && frame<1740 ? 5 : frame>=2100 ? 10 : 30)==0) || (!capture && !replay && IsKeyPressed(KEY_F12))) {
            if (!DirectoryExists("../artifacts")) MakeDirectory("../artifacts");
            Image image = LoadImageFromScreen();
            const char *path = TextFormat("../artifacts/%s.png", capture ? view : replay ? TextFormat("motion-%03d",frame) : "screenshot");
            if (!ExportImage(image, path)) {
                console_log(&console, ERROR_LINE, "Could not save screenshot");
                if (capture) status = 1;
            }
            UnloadImage(image);
        }
        EndDrawing();
    }
    game_title(&game);
    sound_close();
    kingdom_close();
    gui_shutdown();
    menu_shutdown();
    CloseWindow();
    return status;
}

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
        .tap = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT),
        .eat = IsKeyPressed(KEY_F),
        .journal = IsKeyPressed(KEY_J),
        .load = IsKeyPressed(KEY_Q),
        .hitch = IsKeyPressed(KEY_R),
        .travel = IsKeyPressed(KEY_T),
        .choice = (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) - (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)),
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
            game_update(g,(Input){.use=true},1.f/60);
            return "tutorial";
        case 7:
            game_start(g);
            game_update(g,(Input){.journal=true},1.f/60);
            return "journal";
        case 8:
            game_start(g);
            g->visit=g->notice_time=0;
            game_update(g,(Input){0},.05f);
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
            g->player=(Vector3){8,0,-6};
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
            game_title(g);
            g->demo=true;
            return "demo";
        case 16:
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
            if (frame==420) break;
            Input in = {.forward=frame<240 ? 1 : -1, .right=frame<45 || (frame>135 && frame<185),
                        .tap=frame%12==0, .jump=frame==73 || frame==202};
            game_update(&game,in,1.f/60);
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
        if ((capture && frame % 2) || (replay && frame%30==0) || (!capture && !replay && IsKeyPressed(KEY_F12))) {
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

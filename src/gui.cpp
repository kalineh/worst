extern "C" {
#include "gui.h"
}
#include "imgui.h"
#include "rlImGui.h"
#include <cstdio>
#include <cstring>

static ImFont *mono;

void gui_init() {
    rlImGuiBeginInitImGui();
    ImGuiIO &io = ImGui::GetIO();
    io.IniFilename = io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui::StyleColorsDark();
    io.FontDefault = io.Fonts->AddFontFromFileTTF("assets/ui/Barlow-SemiBold.ttf", 18);
    mono = io.Fonts->AddFontDefaultVector();
    ImGui::GetStyle().FontSizeBase = 18;
    rlImGuiEndInitImGui();
}

void gui_shutdown() {
    rlImGuiShutdown();
}

static int edit(ImGuiInputTextCallbackData *data) {
    Console *c = (Console *)data->UserData;
    if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter)
        return data->EventChar == '`' || data->EventChar == '~';
    if (data->EventFlag == ImGuiInputTextFlags_CallbackEdit) {
        c->completing = false;
        return 0;
    }
    memmove(c->input, data->Buf, data->BufTextLen + 1);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory)
        console_history(c, data->EventKey == ImGuiKey_UpArrow ? -1 : 1);
    else if (data->CursorPos == data->BufTextLen) console_complete(c);
    else return 0;

    char result[LINE_SIZE];
    snprintf(result, sizeof(result), "%s", c->input);
    data->DeleteChars(0, data->BufTextLen);
    data->InsertChars(0, result);
    return 0;
}

static void terminal(Console *c, Game *g) {
    ImVec2 size = ImGui::GetIO().DisplaySize;
    if (!c->full) size.y = size.y > 600 ? size.y * .48f : 280;
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize(size);
    if (c->focus) ImGui::SetNextWindowFocus();
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(.012f,.018f,.024f,.96f));
    ImGui::Begin("##console", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);
    ImGui::PushFont(mono, 16);
    float footer = ImGui::GetFrameHeightWithSpacing() + ImGui::GetTextLineHeightWithSpacing() + 5;
    ImGui::BeginChild("log", {0,-footer}, 0, ImGuiWindowFlags_HorizontalScrollbar);
    for (int i = 0; i < c->length; i++) {
        const Line &line = c->lines[(c->start+i) % LOG_LINES];
        ImGui::TextDisabled("%8.2f", line.seconds);
        ImGui::SameLine();
        ImVec4 color = line.kind == INFO ? ImVec4(.9f,.9f,.85f,1) :
                       line.kind == COMMAND ? ImVec4(.47f,.8f,.94f,1) : ImVec4(1,.5f,.4f,1);
        const char *tag = line.kind == INFO ? "INFO" : line.kind == COMMAND ? "COMMAND" : "ERROR";
        ImGui::TextColored(color, "[%s] %s", tag, line.text);
    }
    if (c->scroll) ImGui::SetScrollHereY(1);
    c->scroll = false;
    ImGui::EndChild();
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored({1,.8f,.35f,1}, ">");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1);
    if (c->focus) ImGui::SetKeyboardFocusHere();
    c->focus = false;
    if (ImGui::InputText("##input", c->input, LINE_SIZE, ImGuiInputTextFlags_EnterReturnsTrue |
            ImGuiInputTextFlags_CallbackCompletion | ImGuiInputTextFlags_CallbackHistory |
            ImGuiInputTextFlags_CallbackEdit | ImGuiInputTextFlags_CallbackCharFilter, edit, c)) {
        console_run(c, g, c->input);
        c->input[0] = 0;
        c->focus = true;
    }
    ImGui::TextDisabled("Tab complete | 2x list | Up/Down history | Shift+` full | Ctrl+` repeat | Esc close");
    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleColor();
}

static void profiler(const Profile *p) {
    ImGui::SetNextWindowPos({ImGui::GetIO().DisplaySize.x-16,16}, ImGuiCond_Always, {1,0});
    ImGui::SetNextWindowBgAlpha(.92f);
    ImGui::Begin("Profiler", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::PushFont(mono, 16);
    float total = 0;
    int count = 0;
    for (float ms : p->frame) {
        if (ms > 0) { total += ms; count++; }
    }
    ImGui::Text("F3   %.0f FPS   %.2f ms", total > 0 ? 1000*count/total : 0, GetFrameTime()*1000);
    ImGui::PlotLines("##ms", p->frame, 180, p->next, "Frame (ms)", 0, 34, {260,75});
    ImGui::Text("CPU update       %7.3f ms", p->update_ms);
    ImGui::Text("Scene submit     %7.3f ms", p->scene_ms);
    ImGui::Text("UI submit        %7.3f ms", p->ui_ms);
    ImGui::PopFont();
    ImGui::End();
}

static void debug_menu(Game *g) {
    ImGui::SetNextWindowPos({16,16}, ImGuiCond_Once);
    ImGui::SetNextWindowSize({285,0});
    if (ImGui::Begin("Debug   F6", &g->debug, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (ImGui::Button("New Game", {-1,0})) game_start(g);
        if (g->page != TITLE) {
            if (ImGui::Button("Return to Title", {-1,0})) game_title(g);
            ImGui::Text("Sim   %.2f s", g->time);
            ImGui::Text("XYZ   %.2f  %.2f  %.2f", g->player.x, g->player.y, g->player.z);
            ImGui::Checkbox("Grid", &g->grid);
            if (g->page == PLAY && ImGui::Button(g->free_camera ? "Follow camera (F4)" : "Free camera (F4)"))
                game_free_camera(g);
        }
        ImGui::Checkbox("Profiler (F3)", &g->profiler);
        if (ImGui::Button("Graphics", {-1,0})) {
            g->graphics = true;
            g->debug = false;
        }
    }
    ImGui::End();
}

void gui_draw(Game *g, Console *c, const Profile *p) {
    rlImGuiBegin();
    if (g->profiler) profiler(p);
    if (g->debug) {
        ImGui::BeginDisabled(c->open);
        debug_menu(g);
        ImGui::EndDisabled();
    }
    if (c->open) terminal(c, g);
    rlImGuiEnd();
}

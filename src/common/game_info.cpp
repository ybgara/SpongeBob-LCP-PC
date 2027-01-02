#include "app/app.h"
#include "app/panel.h"
#include "game_names.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "core/input.h"

static void PadWithKeyboard(int port, input::Pad& pad) {
    app::panel::Pad(port, pad);
    if (port != app::KeyboardPort() || app::panel::IsOpen()) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId()) return;
    auto key = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };

    if (key(VK_UP)) pad.buttons |= 0x0001;
    if (key(VK_DOWN)) pad.buttons |= 0x0002;
    if (key(VK_LEFT)) pad.buttons |= 0x0004;
    if (key(VK_RIGHT)) pad.buttons |= 0x0008;
    if (key(VK_RETURN)) pad.buttons |= 0x0010;  // Start
    if (key(VK_BACK)) pad.buttons |= 0x0020;    // Back

    const int tombol[8] = {VK_SPACE, 'K', 'J', 'I', 'U', 'O', 'Q', 'E'};  // A B X Y hitam putih LT RT
    for (int i = 0; i < 8; i++)
        if (key(tombol[i])) pad.analog[i] = 0xFF;

    if (key('A')) pad.lx = -32767;
    if (key('D')) pad.lx = 32767;
    if (key('W')) pad.ly = 32767;
    if (key('S')) pad.ly = -32767;
}
bool g_cheat[10];   // 0-8 per cheat, 9 = semua
bool g_cheat_ulang;
static void GambarCheat() {
    static const char* nama[10] = {"Story Silver", "Story Gold", "Galeri artwork", "Action figure",
        "Mother of Pearl", "Hook Line and Cheddar", "Tethered and Weathered", "Loot Scootin'",
        "Movie Maker", "Unlock Semua"};
    app::panel::Section("CHEAT");
    for (int i = 0; i < 10; i++)
        if (app::panel::OptionRow(nama[i], g_cheat[i] ? "ON" : "OFF")) g_cheat[i] = !g_cheat[i];
    if (app::panel::ButtonRow("Terapkan ulang")) g_cheat_ulang = true;
}
static void ResetCheat() { for (bool& c : g_cheat) c = false; }
static void SiapkanCheat() { app::panel::AddTab({"CHEAT", GambarCheat, ResetCheat}); }
// what the runtime asks of the game; strings must be set, hooks may stay null
// GAME_TITLE, GAME_EXE and GAME_XBE come from config/game.toml, L"" makes them wide
const app::GameInfo app::kGame = {
    .title = L"" GAME_TITLE " - XBE Recomp",        // window and splash
    .short_title = L"" GAME_TITLE " - XBE Recomp",  // message boxes
    .name = L"" GAME_EXE,                 // window classes, crash dumps, handover event
    .log = GAME_EXE,                      // log file prefix
    .settings = "settings.toml",          // settings file beside the exe
    .splash = L"splash",                  // optional splash.png or splash.bmp beside the exe
    .missing = L"Put the game in the assets folder: its disc image (.iso), or " GAME_XBE " with its folders beside it.",
    .images = {{GAME_XBE, GAME_EXE}},     // each recompiled xbe and its exe, for title launches
    .options = {{"cheat_0", &g_cheat[0], nullptr}, {"cheat_1", &g_cheat[1], nullptr}, {"cheat_2", &g_cheat[2], nullptr}, {"cheat_3", &g_cheat[3], nullptr}, {"cheat_4", &g_cheat[4], nullptr}, {"cheat_5", &g_cheat[5], nullptr}, {"cheat_6", &g_cheat[6], nullptr}, {"cheat_7", &g_cheat[7], nullptr}, {"cheat_8", &g_cheat[8], nullptr}, {"cheat_9", &g_cheat[9], nullptr}},                        // game settings kept in the settings file
    .load = nullptr,                      // reads more from the settings file's toml::table
    .save = nullptr,                      // writes more into it
    .init = SiapkanCheat,                      // after the settings load, before the window and boot
    .loaded = nullptr,                    // image in memory, before its entry point runs
    .window = nullptr,                    // the game window is up
    .message = app::panel::Message,       // window messages first; true takes one
    .ui = app::panel::Draw,               // ImGui drawing each frame, the settings panel on F10
    .pad = PadWithKeyboard,               // changes a polled pad
    .rumble = nullptr,                    // changes a rumble before it is set
    .font = nullptr,                      // reads a .ttf from the game's files for the F10 panel
    .picture_font = nullptr,              // or its letters as a picture
    .title_frame_rate = true,             // locked to the game's own rate; drop it once its speed is proven above
    .keyboard = true,                    // src feeds it the keyboard and mouse, INPUT DEVICES offers them
};

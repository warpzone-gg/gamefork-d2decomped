// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): the Warpzone baseline over libwarpzone
// (docs/WARPZONE.md). Accounts per seat, progress sync of each seat's hero,
// common settings, controller glyphs, warp mode with the warp menu, and the
// pause on a lost controller. Everything Warpzone-specific lives here; the
// upstream files only call in at a few marked places.
#pragma once

#include "common.hpp"
#include "input/gamepad_map.hpp"
#include "platform.hpp"
#include "scene.hpp"
#include "ui.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <initializer_list>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace d2d::client {
struct ClientSession;
class Gamepads;
struct Lobby;
struct CharSelectUI;
}

namespace d2d::client::wz {

inline constexpr const char* kGame = "diablo2-couch";

// ---- start: launch arguments and common settings ----------------------------

struct Launch {
    bool warp = false;                    // --warpzone-warp (or the player's "start in warp mode")
    std::vector<std::string> players;     // --warpzone-players / the hand-off: local account ids, seat order
};
// Reads the Warpzone arguments and settings once, before the window opens.
void init(int argc, char** argv, const std::filesystem::path& user_dir);
[[nodiscard]] const Launch& launch();

// ---- mods from the archive (docs/WARPZONE.md "Mods") --------------------------

// The mod set the player chose in the launcher's Mods tab, in load order: the
// unpacked folder of each installed version (descriptor [mods] install =
// "extract"), read from <Warpzone home>/mods/diablo2-couch/active.lock.json.
// Empty without one; a mod that isn't installed is skipped and logged.
[[nodiscard]] std::vector<std::filesystem::path> active_mods();

// ---- save data per account (libwarpzone 0.3.24, docs/WARPZONE.md) ------------

// The primary account's save directory (seat 1's: the launch's first player,
// else the machine's current player): heroes, their .key/.ma* files and the
// game's own options (kOptionsFile). The old shared `legacy` save/ folder is
// copied to the first account that asks, once. `legacy` itself when Warpzone
// has no directory to give.
[[nodiscard]] std::filesystem::path start_save_dir(const std::filesystem::path& legacy);
inline constexpr const char* kOptionsFile = "options.cfg";
// Seat 1's account after start_save_dir ("primary" or a local id; "" before).
[[nodiscard]] std::string primary_account();
// d2d.cfg's keys that are the player's options, kept per account in
// kOptionsFile (the rest: display, volumes, data paths, stay the machine's).
[[nodiscard]] bool is_option_key(std::string_view key);

// The launcher's settings for all games (WARPZONE_SETTINGS / <home>/settings.json).
// `managed`: started by the Warpzone launcher (it passes WARPZONE_SETTINGS), so
// they apply; a start on its own keeps d2d.cfg's.
struct Common { bool managed = false; bool fullscreen = true; int master_volume = 100, music_volume = 80; };
[[nodiscard]] Common common_settings();

// ---- languages (apps/d2d/i18n, docs/WARPZONE.md) -------------------------------

// Our own text in the launcher's language (libwarpzone's Fluent catalogs: the
// common setting, then the system's, then English). The game's text is the
// player's MPQs' and stays as it is.
struct TrArg {
    TrArg(std::string_view s) : text(s) {}          // NOLINT(google-explicit-constructor)
    TrArg(const std::string& s) : text(s) {}        // NOLINT(google-explicit-constructor)
    TrArg(const char* s) : text(s) {}               // NOLINT(google-explicit-constructor)
    TrArg(int n) : number(n), is_number(true) {}    // NOLINT(google-explicit-constructor)
    std::string_view text;
    std::int64_t number = 0;
    bool is_number = false;
};
[[nodiscard]] std::string tr(std::string_view key, std::initializer_list<std::pair<std::string_view, TrArg>> args = {});
// UTF-8 text in D2's font; what the font lacks (Cyrillic, Chinese) in GNU
// Unifont's glyphs (couch_i18n.inc). Its width.
int draw_text(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top, std::string_view text,
              std::array<std::uint8_t, 3> rgb);
[[nodiscard]] int text_width(const d2d::font::Font& font, std::string_view text);

// ---- glyphs -------------------------------------------------------------------

// The glyph name of a pad button ("south", "lb", "menu" ...).
[[nodiscard]] std::string_view glyph_name(pad::Button button);
// Draws the glyph `name` `height` px tall with its top left at x, top into the
// RGBA framebuffer; its width (0: unknown name).
int draw_glyph(std::vector<std::uint8_t>& framebuffer, int x, int top, int height, std::string_view name, pad::Family family);
// A hint: the glyph, then `label` in the font, tinted; its width. Keyboard
// play gets the key's cap instead (`key`, e.g. "key:esc"), mouse play none.
int draw_hint(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top,
              std::string_view button, std::string_view key, std::string_view label, std::array<std::uint8_t, 3> rgb, pad::Family family);
[[nodiscard]] int hint_width(const d2d::font::Font& font, std::string_view button, std::string_view key, std::string_view label);

// Input mode (wz_input_tracker): controller glyphs only while a pad is what plays.
void input_pad(pad::Family family);
void input_pad_plugged(pad::Family family, bool in);
void input_key();
void input_mouse(float dx, float dy, bool button);
[[nodiscard]] bool pad_hints();   // controller glyphs (else keycaps)

// ---- accounts ------------------------------------------------------------------

struct Account { std::string id, name; std::int64_t last_used = 0; bool conflict = false; int order = 0; };   // order: the machine's list (primary first)
[[nodiscard]] std::vector<Account> accounts();   // most recently used first
[[nodiscard]] std::string account_name(std::string_view id);

// ---- the per-run state ----------------------------------------------------------

class Couch {
public:
    Couch(const std::filesystem::path& save_dir, bool no_save);
    ~Couch();
    Couch(const Couch&) = delete;
    Couch& operator=(const Couch&) = delete;

    // Every frame, before the pads and keys reach the game: the warp start,
    // the warp menu's and the prompts' input (they eat it while up), opening
    // the warp menu, a lost controller's pause. `keys` may be changed.
    struct Frame {
        Screen screen;
        std::vector<SDL_Keycode>& keys;
        Mouse& mouse;
        Gamepads& gamepads;
        Scene* scene;
        ClientSession& session;
        Lobby& lobby;
        CharSelectUI& csu;
        bool coop_game;
        std::function<int(int)> seat_pad;          // a co-op seat's pad id; -1 free, -2 held (its pad gone)
        std::function<void(int)> drop_seat;        // a held seat's player leaves now (saved)
        std::function<void(int)> join_pad;         // a pad without a seat takes one (its roster)
        std::uint32_t now_ms;
        // A new hero (d2d's default class) saved under `name` into the shown folder,
        // the saves reloaded: its index in scene->saves, -1 if it could not be made.
        std::function<int(const std::string&)> new_hero = {};
    };
    void frame(Frame& f);
    // Whether the game's own input is off this frame (an overlay is up, or
    // the buttons that closed it are still held).
    [[nodiscard]] bool modal() const { return modal_; }
    [[nodiscard]] bool paused() const { return menu_.open; }
    // A key went down or up (repeats ignored): the warp menu's held keys.
    // SDLK_UNKNOWN up: every key let go (focus lost).
    void key_event(SDL_Keycode key, bool down);
    // Drawn over the screen (after the game, before the cursor).
    void draw(std::vector<std::uint8_t>& framebuffer, Screen screen, const Scene& scene, const ClientSession& session, const Lobby& lobby, const Gamepads& gamepads);

    // A game began / ended (back to character select or quit): accounts touched,
    // heroes put into each account's saves, the warp state written.
    void game_started(const ClientSession& session, const Lobby& lobby);
    void game_ended(const ClientSession& session);
    // The heroes in the game now (seat order), their accounts.
    void note_party(const ClientSession& session);

    // An account's name being typed (a new account, a link code).
    [[nodiscard]] bool typing() const { return typing_.has_value(); }
    void text(std::string_view typed, bool backspace);

    // The save directory changed under character select (a cloud save came down).
    bool saves_changed = false;
    // Seat 1 took another account: its save directory replaces the current one.
    // Taken (true, `dir` set) only outside a game; the game then loads its saves
    // and options from there.
    [[nodiscard]] bool take_save_dir(std::filesystem::path& dir);
    // A hero deleted at character select: out of its folder owner's kept saves too.
    void hero_deleted(const std::string& hero);
    // A switch to another game was started: quit now.
    bool quit_now = false;

    // devctl `wz ...` (tests).
    std::string devctl(const std::vector<std::string>& args, ClientSession& session);

    // Seat accounts (0 = player 1).
    std::array<std::string, 4> seat_account{};

private:
    struct Worker;
    struct Prompt { std::string account, save, title, text; enum Kind { Download, Upload, Notice } kind = Download; };
    struct Menu { bool open = false; std::string reason; int page = 0; int pick = 0; std::uint32_t hold_since = 0; float hold = 0; std::string switch_list_json; bool listing = false; bool for_loss = false; };
    struct Typing { int seat = 0; bool link = false; std::string text; };

    void ensure_account(int seat);
    void cycle_account(int seat, Scene* scene, Lobby* lobby, CharSelectUI* csu, std::string_view from = {});
    void apply_account(int seat, Scene* scene, Lobby* lobby, CharSelectUI* csu);
    void finish_typing();
    void follow_seat1();
    void start_sync();
    void post(std::function<void()> job);
    void run_main_jobs();
    void warp_start(Frame& f);
    void menu_input(Frame& f, const std::vector<std::pair<int, pad::Sample>>& pads);
    void prompt_input(Frame& f, const std::vector<std::pair<int, pad::Sample>>& pads);
    void remember_hero(int seat, const std::string& hero);
    void achievements(const ClientSession& session, std::uint32_t now_ms);
    void put_hero(const std::string& account, const std::string& hero, int level, int cls, bool ask = true);   // ask: the upload question
    void switch_game(const std::string& to, ClientSession& session);
    static bool refresh_kept(const std::string& account, const std::filesystem::path& dir, bool add_missing);
    static bool take_cloud(const std::string& account, const std::string& name, const std::filesystem::path& save_dir);

    std::filesystem::path save_dir_;
    std::filesystem::path next_save_dir_;   // seat 1's new account's, until taken
    bool reapply_ = false;                  // the seats' heroes picked again from the new folder
    bool no_save_ = false;
    std::shared_ptr<Worker> worker_;
    std::vector<Prompt> prompts_;
    std::array<std::array<int, 4>, 3> prompt_hits_{};   // the shown question's answers (x, y, w, h in mouse pixels), for a click or tap
    bool pointer_wait_ = false;                          // the click or tap that answered is still down: not the screen's below
    Menu menu_;
    std::optional<Typing> typing_;
    bool modal_ = false, release_wait_ = false;
    std::vector<std::pair<int, std::array<bool, std::size_t(pad::Button::Count)>>> held_, down_;   // last frame's buttons per pad
    std::vector<int> lost_;              // the seats whose pad went (0 = player 1)
    std::array<int, 4> last_pad_{ -1, -1, -1, -1 };
    std::array<std::string, 4> party_{}; // the heroes in the game by seat
    Screen prev_screen_ = Screen::Title;
    std::uint64_t frames_ = 0;
    bool pass_esc_ = false;
    int warp_stage_ = 0;                 // 0 waiting for the menus, 1 picked, 2 done
    std::uint32_t warp_since_ = 0;
    std::vector<std::string> warp_heroes_;
    int warp_difficulty_ = -1;
    int mode_difficulty_ = -1;           // the mode page's pick: the game restarts on it
    std::vector<SDL_Keycode> keys_held_; // keyboard keys down now (the hold to quit)
    bool fetched_ = false;
    // The kit achievements (achievements()): per seat the hero last looked at and
    // its act bosses down then; "account\nid" already sent this run; what shows.
    std::array<std::pair<std::string, std::uint16_t>, 4> boss_hero_{};
    std::set<std::string> unlocked_;
    struct Toast { int seat = 0; std::string name; std::uint32_t until_ms = 0; };
    std::vector<Toast> toasts_;
    friend struct CouchTest;
};

}  // namespace d2d::client::wz

// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): definitions for couch_wz.hpp. docs/WARPZONE.md has
// what each part does for the player.
#include "couch_wz.hpp"
#include "couch_online.hpp"   // fork: online co-op through a Warpzone room
#include "couch_i18n.inc"   // fork: our text in six languages, the Unifont glyphs it needs

#include "frontend/frontend.hpp"
#include "input/gamepad.hpp"
#include "frontend/lobby.hpp"
#include "screen.hpp"
#include "session.hpp"

#include <achievements.hpp>   // fork: the kit achievements (components/couch)
#include <character_name.hpp>
#include <log.hpp>
#include <userdir.hpp>
#include <warpzone.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <format>
#include <fstream>
#include <map>
#include <mutex>
#include <thread>
#include <variant>

namespace fs = std::filesystem;

namespace d2d::client::wz {

// ---- a small JSON reader (libwarpzone answers in JSON) -------------------------

namespace {

struct Json {
    enum class Type { Null, Bool, Number, String, Array, Object } type = Type::Null;
    bool boolean = false;
    double number = 0;
    std::string string;
    std::vector<Json> array;
    std::vector<std::pair<std::string, Json>> object;

    [[nodiscard]] const Json& operator[](std::string_view key) const {
        static const Json kNull;
        for (const auto& [name, value] : object) if (name == key) return value;
        return kNull;
    }
    [[nodiscard]] std::string str(std::string_view fallback = {}) const { return type == Type::String ? string : std::string(fallback); }
    [[nodiscard]] std::int64_t integer(std::int64_t fallback = 0) const { return type == Type::Number ? std::int64_t(number) : fallback; }
    [[nodiscard]] bool truthy() const { return type == Type::Bool ? boolean : false; }
};

struct Parser {
    std::string_view text;
    std::size_t at = 0;
    void space() { while (at < text.size() && (text[at] == ' ' || text[at] == '\n' || text[at] == '\r' || text[at] == '\t')) ++at; }
    bool eat(char c) { space(); if (at < text.size() && text[at] == c) { ++at; return true; } return false; }
    std::string string_value() {
        std::string out;
        if (!eat('"')) return out;
        while (at < text.size() && text[at] != '"') {
            char c = text[at++];
            if (c == '\\' && at < text.size()) {
                const char e = text[at++];
                switch (e) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case 'r': out += '\r'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'u': {
                        unsigned code = 0;
                        for (int i = 0; i < 4 && at < text.size(); ++i, ++at) {
                            const char h = text[at];
                            code = code * 16 + unsigned(h >= 'a' ? h - 'a' + 10 : h >= 'A' ? h - 'A' + 10 : h - '0');
                        }
                        if (code < 0x80) out += char(code);
                        else if (code < 0x800) { out += char(0xc0 | (code >> 6)); out += char(0x80 | (code & 0x3f)); }
                        else { out += char(0xe0 | (code >> 12)); out += char(0x80 | ((code >> 6) & 0x3f)); out += char(0x80 | (code & 0x3f)); }
                        break;
                    }
                    default: out += e;
                }
            } else {
                out += c;
            }
        }
        ++at;
        return out;
    }
    Json value() {
        Json out;
        space();
        if (at >= text.size()) return out;
        const char c = text[at];
        if (c == '{') {
            ++at;
            out.type = Json::Type::Object;
            if (eat('}')) return out;
            do {
                space();
                std::string key = string_value();
                if (!eat(':')) return out;
                out.object.emplace_back(std::move(key), value());
            } while (eat(','));
            eat('}');
        } else if (c == '[') {
            ++at;
            out.type = Json::Type::Array;
            if (eat(']')) return out;
            do out.array.push_back(value()); while (eat(','));
            eat(']');
        } else if (c == '"') {
            out.type = Json::Type::String;
            out.string = string_value();
        } else if (text.substr(at, 4) == "true") {
            out.type = Json::Type::Bool; out.boolean = true; at += 4;
        } else if (text.substr(at, 5) == "false") {
            out.type = Json::Type::Bool; at += 5;
        } else if (text.substr(at, 4) == "null") {
            at += 4;
        } else {
            const std::size_t from = at;
            while (at < text.size() && (std::isdigit(static_cast<unsigned char>(text[at])) || text[at] == '-' || text[at] == '+' || text[at] == '.' || text[at] == 'e' || text[at] == 'E')) ++at;
            out.type = Json::Type::Number;
            out.number = std::strtod(std::string(text.substr(from, at - from)).c_str(), nullptr);
        }
        return out;
    }
};

Json parse(std::string_view text) { Parser parser{ text }; return parser.value(); }

std::string quote(std::string_view text) {
    std::string out = "\"";
    for (const char c : text) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (static_cast<unsigned char>(c) < 0x20) out += std::format("\\u{:04x}", int(static_cast<unsigned char>(c)));
        else out += c;
    }
    return out + "\"";
}

std::string dump(const Json& value) {
    switch (value.type) {
        case Json::Type::Null: return "null";
        case Json::Type::Bool: return value.boolean ? "true" : "false";
        case Json::Type::Number: return value.number == std::floor(value.number) && std::abs(value.number) < 1e15 ? std::format("{}", std::int64_t(value.number)) : std::format("{}", value.number);
        case Json::Type::String: return quote(value.string);
        case Json::Type::Array: {
            std::string out = "[";
            for (const auto& item : value.array) out += (out.size() > 1 ? "," : "") + dump(item);
            return out + "]";
        }
        case Json::Type::Object: {
            std::string out = "{";
            for (const auto& [key, item] : value.object) out += (out.size() > 1 ? "," : "") + quote(key) + ":" + dump(item);
            return out + "}";
        }
    }
    return "null";
}

// A string libwarpzone allocated, as text (freed); "" for NULL.
std::string take(char* allocated) {
    if (!allocated) return {};
    std::string out = allocated;
    wz_string_free(allocated);
    return out;
}

std::string last_error() { const char* e = wz_last_error(); return e ? e : ""; }

std::int64_t unix_now() { return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count(); }

// ---- process-wide state ---------------------------------------------------------

Launch g_launch;
fs::path g_user_dir;
wz_input_tracker* g_input = nullptr;

struct GlyphKey {
    std::string name; int height; int family;
    auto operator<=>(const GlyphKey&) const = default;
};
struct GlyphImage { int width = 0, height = 0; std::vector<std::uint8_t> rgba; };
std::map<GlyphKey, GlyphImage> g_glyphs;

std::uint32_t wz_family(pad::Family family) {
    switch (family) {
        case pad::Family::PlayStation: return WZ_PAD_PLAYSTATION;
        case pad::Family::Nintendo:    return WZ_PAD_NINTENDO;
        default:                       return WZ_PAD_XBOX;   // the Deck's own: Xbox letters
    }
}

const GlyphImage& glyph(std::string_view name, int height, pad::Family family) {
    const GlyphKey key{ std::string(name), height, int(family) };
    if (const auto found = g_glyphs.find(key); found != g_glyphs.end()) return found->second;
    GlyphImage image;
    wz_glyph_style style{ wz_family(family), 0, 0, 0 };
    const std::string text(name);
    if (const auto width = wz_glyph_width(text.c_str(), std::uint32_t(height), &style); width > 0) {
        image.rgba.resize(std::size_t(width) * std::size_t(height) * 4);
        image.width = int(wz_glyph_render(text.c_str(), std::uint32_t(height), &style, image.rgba.data(), image.rgba.size()));
        image.height = height;
    }
    return g_glyphs.emplace(key, std::move(image)).first->second;
}

void darken(std::vector<std::uint8_t>& framebuffer, int x, int top, int width, int height, int keep) {
    const int fb_w = fb_width(framebuffer);
    for (int y = std::max(top, 0); y < std::min(top + height, fb_height()); ++y)
        for (int px = std::max(x, 0); px < std::min(x + width, fb_w); ++px) {
            auto* p = &framebuffer[(std::size_t(y) * std::size_t(fb_w) + std::size_t(px)) * 4];
            for (int c = 0; c < 3; ++c) p[c] = std::uint8_t(p[c] * keep / 256);
        }
}

void fill(std::vector<std::uint8_t>& framebuffer, int x, int top, int width, int height, std::array<std::uint8_t, 3> rgb) {
    const int fb_w = fb_width(framebuffer);
    for (int y = std::max(top, 0); y < std::min(top + height, fb_height()); ++y)
        for (int px = std::max(x, 0); px < std::min(x + width, fb_w); ++px) {
            auto* p = &framebuffer[(std::size_t(y) * std::size_t(fb_w) + std::size_t(px)) * 4];
            p[0] = rgb[0]; p[1] = rgb[1]; p[2] = rgb[2];
        }
}

// A ring (outer radius r, `thick` px wide) around cx, cy: `fraction` of it from
// twelve o'clock clockwise in rgb, the rest in `rest` (the hold-to-quit ring).
void ring(std::vector<std::uint8_t>& framebuffer, int cx, int cy, int r, int thick, float fraction, std::array<std::uint8_t, 3> rgb, std::array<std::uint8_t, 3> rest) {
    const int fb_w = fb_width(framebuffer);
    for (int y = -r; y <= r; ++y)
        for (int x = -r; x <= r; ++x) {
            const float d = std::sqrt(float(x * x + y * y));
            if (d > float(r) || d < float(r - thick)) continue;
            const int px = cx + x, py = cy + y;
            if (px < 0 || px >= fb_w || py < 0 || py >= fb_height()) continue;
            float angle = std::atan2(float(x), float(-y)) / (2.f * 3.14159265f);   // 0 at the top, clockwise
            if (angle < 0) angle += 1.f;
            const auto& c = angle < fraction ? rgb : rest;
            auto* p = &framebuffer[(std::size_t(py) * std::size_t(fb_w) + std::size_t(px)) * 4];
            p[0] = c[0]; p[1] = c[1]; p[2] = c[2];
        }
}

const d2d::palette::Palette& text_pal(const Scene& scene) { return scene.act_pal.entries().empty() ? scene.pal : scene.act_pal; }

int print(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top, std::string_view words,
         std::array<std::uint8_t, 3> rgb) {
    return draw_text(framebuffer, scene, font, x, top, words, rgb);
}

constexpr std::array<std::uint8_t, 3> kGold{ 199, 179, 119 }, kWhite{ 235, 235, 235 }, kGrey{ 140, 140, 140 }, kRed{ 230, 80, 80 };

std::string hero_file(std::string_view hero) { return std::string(hero) + ".d2s"; }

std::string class_word(int cls) {
    static constexpr std::array<const char*, 7> kNames{ "class-amazon", "class-sorceress", "class-necromancer", "class-paladin", "class-barbarian", "class-druid", "class-assassin" };
    return cls >= 0 && cls < 7 ? tr(kNames[std::size_t(cls)]) : "";
}

}  // namespace

// ---- languages ------------------------------------------------------------------

namespace {
void add_catalogs() {
    static const bool added = [] {
        for (const auto& [lang, ftl] : i18n_data::kCatalogs)
            if (wz_i18n_add_catalog(lang, ftl) != 0) d2d::log::warn("warpzone: catalog {}: {}", lang, last_error());
        return true;
    }();
    (void)added;
}

// The next code point of UTF-8 `text` at `at` (advanced); U+FFFD for a broken one.
char32_t next_code(std::string_view text, std::size_t& at) {
    const auto lead = static_cast<unsigned char>(text[at++]);
    if (lead < 0x80) return lead;
    const int more = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : -1;
    if (more < 0) return 0xFFFD;
    char32_t code = lead & (0x3F >> more);
    for (int i = 0; i < more; ++i) {
        if (at >= text.size() || (static_cast<unsigned char>(text[at]) & 0xC0) != 0x80) return 0xFFFD;
        code = (code << 6) | (static_cast<unsigned char>(text[at++]) & 0x3F);
    }
    return code;
}

const i18n_data::Glyph* unifont(char32_t code) {
    const auto& all = i18n_data::kGlyphs;
    const auto found = std::ranges::lower_bound(all, code, {}, &i18n_data::Glyph::code);
    return found != all.end() && found->code == code ? &*found : nullptr;
}

// D2's font draws the code point (ASCII, and Latin-1 where its table has it).
bool in_font(const d2d::font::Font& font, char32_t code) { return code < 0x80 || (code < 0x100 && font.find(std::uint16_t(code))); }
// A text with anything D2's font lacks (Russian, Chinese) is all in Unifont, so its
// digits and names match the rest of the line.
bool all_in_font(const d2d::font::Font& font, std::string_view text) {
    for (std::size_t at = 0; at < text.size();) if (!in_font(font, next_code(text, at))) return false;
    return true;
}
// UTF-8 text all in D2's font as the Latin-1 bytes it takes.
std::string latin1_of(std::string_view text) {
    std::string out;
    for (std::size_t at = 0; at < text.size();) out += char(next_code(text, at));
    return out;
}
}  // namespace

std::string tr(std::string_view key, std::initializer_list<std::pair<std::string_view, TrArg>> args) {
    add_catalogs();
    std::string json;
    for (const auto& [name, value] : args)
        json += (json.empty() ? "{" : ",") + quote(std::string(name)) + ":" + (value.is_number ? std::to_string(value.number) : quote(std::string(value.text)));
    if (!json.empty()) json += "}";
    const std::string name(key);
    std::string out(512, '\0');
    auto size = wz_i18n_text(name.c_str(), json.empty() ? nullptr : json.c_str(), out.data(), out.size());
    if (size >= out.size()) {
        out.assign(size + 1, '\0');
        size = wz_i18n_text(name.c_str(), json.empty() ? nullptr : json.c_str(), out.data(), out.size());
    }
    out.resize(std::min(size, out.size()));
    return out;
}

int text_width(const d2d::font::Font& font, std::string_view text) {
    if (all_in_font(font, text)) return font.measure(latin1_of(text));
    int width = 0;
    for (std::size_t at = 0; at < text.size();) if (const auto* g = unifont(next_code(text, at))) width += g->width;
    return width;
}

int draw_text(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top, std::string_view text,
              std::array<std::uint8_t, 3> rgb) {
    const int fb_w = fb_width(framebuffer);
    if (all_in_font(font, text)) {
        const auto latin1 = latin1_of(text);
        font.draw_tinted(framebuffer, std::uint32_t(fb_w), std::uint32_t(fb_height()), text_pal(scene), x, top, latin1, rgb[0], rgb[1], rgb[2]);
        return font.measure(latin1);
    }
    // Unifont is 16 px: centred on the font's line (10 px for font16, 19 for font30).
    const int glyph_top = top + (font.line_height() - 16) / 2;
    int pen = x;
    for (std::size_t at = 0; at < text.size();) {
        const auto* g = unifont(next_code(text, at));
        if (!g) continue;
        for (int row = 0; row < 16; ++row) {
            const int py = glyph_top + row;
            if (py < 0 || py >= fb_height()) continue;
            const auto bits = g->rows[std::size_t(row)];
            for (int col = 0; col < g->width; ++col) {
                if (!(bits & (0x8000u >> unsigned(col)))) continue;
                const int px = pen + col;
                if (px < 0 || px >= fb_w) continue;
                auto* p = &framebuffer[(std::size_t(py) * std::size_t(fb_w) + std::size_t(px)) * 4];
                p[0] = rgb[0]; p[1] = rgb[1]; p[2] = rgb[2]; p[3] = 255;
            }
        }
        pen += g->width;
    }
    return pen - x;
}

namespace {
// `text` in lines at most `width` px wide: broken at spaces, and between any two
// Chinese characters (which have no spaces).
std::vector<std::string> wrap(const d2d::font::Font& font, std::string_view text, int width) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t at = 0;
    while (at < text.size()) {
        // The next piece: a word (up to a space, or one Chinese character).
        std::size_t end = at;
        const auto first = next_code(text, end);
        if (first != ' ' && first < 0x2E80)
            for (std::size_t probe = end; probe < text.size();) {
                const auto code = next_code(text, probe);
                if (code == ' ' || code >= 0x2E80) break;
                end = probe;
            }
        const auto piece = text.substr(at, end - at);
        at = end;
        if (piece == " ") { if (!line.empty()) line += ' '; continue; }
        if (!line.empty() && text_width(font, line + std::string(piece)) > width) {
            while (line.ends_with(' ')) line.pop_back();
            lines.push_back(line);
            line.clear();
        }
        line += piece;
    }
    while (line.ends_with(' ')) line.pop_back();
    if (!line.empty()) lines.push_back(line);
    return lines;
}
}  // namespace

// ---- start --------------------------------------------------------------------

void init(int argc, char** argv, const fs::path& user_dir) {
    g_user_dir = user_dir;
#ifdef __ANDROID__
    // The Android launcher's players (GameActivity puts its extras here), before
    // anything reads the identity: its current player is the primary account.
    if (const char* players = std::getenv("D2COUCH_WZ_PLAYERS"); players && *players) {
        if (wz_adopt_players(players) < 0) d2d::log::warn("warpzone: the launcher's players not adopted: {}", last_error());
    } else if (const char* seed = std::getenv("D2COUCH_WZ_IDENTITY"); seed && *seed) {
        if (wz_adopt_identity(seed) < 0) d2d::log::warn("warpzone: the launcher's player not adopted: {}", last_error());
    }
#endif
    std::string buffer(16384, '\0');
    const auto size = wz_warp_launch_json(argc, const_cast<const char* const*>(argv), buffer.data(), buffer.size());
    const auto launch_json = parse(std::string_view(buffer.data(), std::min(size, buffer.size())));
    g_launch.warp = launch_json["warp"].truthy();
    for (const auto& player : launch_json["players"].array) if (player.type == Json::Type::String) g_launch.players.push_back(player.string);
    if (g_launch.players.empty())
        for (const auto& player : launch_json["handoff"]["players"].array) if (const auto id = player["account"].str(); !id.empty()) g_launch.players.push_back(id);
    if (!g_input) g_input = wz_input_tracker_new(0);
    add_catalogs();
    std::string language(32, '\0');
    language.resize(std::min(wz_i18n_language(language.data(), language.size()), language.size()));
    d2d::log::info("warpzone: libwarpzone {}, warp {}, players {}, language {}", wz_version(), g_launch.warp, g_launch.players.size(), language);
}

const Launch& launch() { return g_launch; }

// ---- mods from the archive -------------------------------------------------

namespace {
// libwarpzone's shared data directory (warpzone-core paths.rs: the launcher's
// and every game's): WARPZONE_HOME, else the platform's data folder.
fs::path warpzone_home() {
#ifdef _WIN32
    const auto env = [](const wchar_t* name) -> fs::path { const wchar_t* v = _wgetenv(name); return v && *v ? fs::path(v) : fs::path{}; };
    if (auto home = env(L"WARPZONE_HOME"); !home.empty()) return home;
    if (auto appdata = env(L"APPDATA"); !appdata.empty()) return appdata / "warpzone";
#else
    const auto env = [](const char* name) -> fs::path { const char* v = std::getenv(name); return v && *v ? fs::path(v) : fs::path{}; };
    if (auto home = env("WARPZONE_HOME"); !home.empty()) return home;
#ifdef __APPLE__
    if (auto home = env("HOME"); !home.empty()) return home / "Library/Application Support/warpzone";
#endif
    if (auto xdg = env("XDG_DATA_HOME"); !xdg.empty()) return xdg / "warpzone";
    if (auto home = env("HOME"); !home.empty()) return home / ".local/share/warpzone";
#endif
    return ".warpzone";
}

std::string read_text(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return in ? std::string(std::istreambuf_iterator<char>(in), {}) : std::string();
}

fs::path utf8_path(const std::string& text) { return fs::path(std::u8string(text.begin(), text.end())); }

}  // namespace

std::vector<fs::path> active_mods() {
    std::vector<fs::path> out;
    const fs::path root = warpzone_home() / "mods" / kGame;
    const std::string text = read_text(root / "active.lock.json");
    if (text.empty()) return out;
    const auto lock = parse(text);
    for (const auto& name_json : lock["order"].array) {
        const std::string name = name_json.str();
        const Json* entry = nullptr;
        for (const auto& candidate : lock["mods"].array) if (candidate["name"].str() == name) entry = &candidate;
        // Names and versions come from the server's lockfile: plain slugs and semver, never a path.
        const std::string version = entry ? (*entry)["version"].str() : std::string();
        if (name.empty() || version.empty() || name.find_first_of("/\\.") != std::string::npos || version.find_first_of("/\\") != std::string::npos
            || version.starts_with('.')) {
            d2d::log::warn("mods: {} in the launcher's mod set is not usable", name);
            continue;
        }
        const fs::path dir = root / utf8_path(name) / utf8_path(version);
        const auto installed = parse(read_text(dir / "warpzone-installed.json"));
        if (installed["sha256"].str() != (*entry)["sha256"].str() || installed["sha256"].str().empty()) {
            d2d::log::warn("mods: {} {} is not installed (start the launcher once to fetch it)", name, version);
            continue;
        }
        const std::string file = installed["file"].str();
        const fs::path content = installed["extracted"].truthy() ? dir / "files"
                               : file.empty() || file.find_first_of("/\\") != std::string::npos ? fs::path{} : dir / utf8_path(file);
        if (content.empty()) { d2d::log::warn("mods: {} {} has no content", name, version); continue; }
        d2d::log::info("  Warpzone mod: {} {}", name, version);
        out.push_back(content);
    }
    return out;
}

// ---- save data per account ------------------------------------------------------

namespace {
std::string g_primary;   // the account whose save directory is in use

std::string path_utf8(const fs::path& path) { const auto text = path.u8string(); return { text.begin(), text.end() }; }

fs::path account_save_dir(const std::string& id) {
    const auto dir = take(wz_accounts_save_dir(id.empty() ? nullptr : id.c_str(), kGame));
    if (dir.empty()) d2d::log::warn("warpzone: no save directory for {}: {}", id.empty() ? "the current player" : id, last_error());
    return dir.empty() ? fs::path{} : utf8_path(dir);
}

// The legacy d2d.cfg's options into the adopting account's options file.
void adopt_options(const fs::path& dir) {
    if (fs::exists(dir / kOptionsFile)) return;
    d2d::userdir::Config cfg;
    d2d::userdir::load_cfg(g_user_dir / "d2d.cfg", cfg);
    std::vector<std::pair<std::string, std::string>> options;
    for (const auto& [key, value] : cfg) if (is_option_key(key) && !value.empty()) options.emplace_back(key, value);
    if (!options.empty() && !d2d::userdir::save_cfg(dir / kOptionsFile, options)) d2d::log::warn("warpzone: the old options not copied");
    std::error_code error;
    if (fs::exists(g_user_dir / "cinematics_seen", error)) fs::copy_file(g_user_dir / "cinematics_seen", dir / "cinematics_seen", fs::copy_options::skip_existing, error);
}
}

bool is_option_key(std::string_view key) {
    static const std::vector<std::string> kKeys = [] {
        std::vector<std::string> keys{ "automap_mode", "automap_fade", "automap_center", "automap_party", "automap_names", "automap_left",
                                       "mini_panel", "popup_hireling", "show_hp_text", "show_mp_text", "click_attack", "click_skill" };
        for (const auto& [pad_key, value] : pad::save_config(pad::Config{})) keys.push_back(pad_key);
        return keys;
    }();
    return std::ranges::find(kKeys, key) != kKeys.end();
}

fs::path start_save_dir(const fs::path& legacy) {
    std::string id = g_launch.players.empty() ? take(wz_accounts_active()) : g_launch.players.front();
    if (id.empty()) id = "primary";
    const auto dir = account_save_dir(id);
    if (dir.empty()) return legacy;
    g_primary = id;
    if (!g_launch.players.empty()) wz_accounts_set_active(id.c_str());   // seat 1 is the launcher's player
    std::error_code error;
    if (fs::is_directory(legacy, error) && !fs::is_empty(legacy, error)) {
        const int adopted = wz_accounts_adopt_legacy_saves(id.c_str(), kGame, path_utf8(legacy).c_str());
        if (adopted == 1) {
            d2d::log::info("warpzone: the old shared saves ({}) copied to {}'s saves", legacy.string(), id);
            adopt_options(dir);
            // Character select lists the newest file first (FUN_00438ad0): the
            // copies keep the old files' times, so the order stays the player's.
            for (const auto& entry : fs::directory_iterator(legacy, error)) {
                if (!entry.is_regular_file(error)) continue;
                const auto copy = dir / entry.path().filename();
                if (fs::is_regular_file(copy, error) && fs::file_size(copy, error) == entry.file_size(error))
                    fs::last_write_time(copy, entry.last_write_time(error), error);
            }
        } else if (adopted < 0) d2d::log::warn("warpzone: the old saves not adopted: {}", last_error());
    }
    d2d::log::info("warpzone: saves of {} in {}", id, dir.string());
    return dir;
}

std::string primary_account() { return g_primary; }

Common common_settings() {
    Common out;
    const char* env = std::getenv("WARPZONE_SETTINGS");
    out.managed = env && *env;
    std::string buffer(4096, '\0');
    const auto size = wz_settings_json(buffer.data(), buffer.size());
    const auto settings = parse(std::string_view(buffer.data(), std::min(size, buffer.size())));
    out.fullscreen = settings["display"].str("borderless") != "windowed";
    // d2d's master volume is the listener's gain (an amplitude); the music's,
    // relative to it. The launcher's volumes are perceptual (gain = v * v).
    const float effects = wz_settings_effects_gain(), music = wz_settings_music_gain();
    out.master_volume = std::clamp(int(std::lround(effects * 100.f)), 0, 100);
    out.music_volume = effects > 0.001f ? std::clamp(int(std::lround(music / effects * 100.f)), 0, 100) : 0;
    return out;
}

// ---- glyphs -------------------------------------------------------------------

std::string_view glyph_name(pad::Button button) {
    switch (button) {
        case pad::Button::South: return "south";
        case pad::Button::East: return "east";
        case pad::Button::West: return "west";
        case pad::Button::North: return "north";
        case pad::Button::Back: return "view";
        case pad::Button::Start: return "menu";
        case pad::Button::LeftShoulder: return "lb";
        case pad::Button::RightShoulder: return "rb";
        case pad::Button::LeftStick: return "ls-press";
        case pad::Button::RightStick: return "rs-press";
        case pad::Button::DpadUp: return "dpad-up";
        case pad::Button::DpadDown: return "dpad-down";
        case pad::Button::DpadLeft: return "dpad-left";
        case pad::Button::DpadRight: return "dpad-right";
        case pad::Button::LeftTrigger: return "lt";
        case pad::Button::RightTrigger: return "rt";
        default: return "";
    }
}

int draw_glyph(std::vector<std::uint8_t>& framebuffer, int x, int top, int height, std::string_view name, pad::Family family) {
    const auto& image = glyph(name, height, family);
    const int fb_w = fb_width(framebuffer);
    for (int y = 0; y < image.height; ++y) {
        const int fy = top + y;
        if (fy < 0 || fy >= fb_height()) continue;
        for (int px = 0; px < image.width; ++px) {
            const int fx = x + px;
            if (fx < 0 || fx >= fb_w) continue;
            const auto* src = &image.rgba[(std::size_t(y) * std::size_t(image.width) + std::size_t(px)) * 4];
            auto* dst = &framebuffer[(std::size_t(fy) * std::size_t(fb_w) + std::size_t(fx)) * 4];
            const int alpha = src[3];
            for (int c = 0; c < 3; ++c) dst[c] = std::uint8_t((src[c] * alpha + dst[c] * (255 - alpha)) / 255);
        }
    }
    return image.width;
}

namespace {
std::string_view hint_glyph(std::string_view button, std::string_view key) { return key.empty() || pad_hints() ? button : key; }
constexpr int kHintHeight = 18;
}

int hint_width(const d2d::font::Font& font, std::string_view button, std::string_view key, std::string_view label) {
    const auto name = hint_glyph(button, key);
    wz_glyph_style style{ WZ_PAD_XBOX, 0, 0, 0 };
    const int glyph_w = int(wz_glyph_width(std::string(name).c_str(), kHintHeight, &style));
    return glyph_w + (label.empty() ? 0 : 5 + text_width(font, label));
}

int draw_hint(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top,
              std::string_view button, std::string_view key, std::string_view label, std::array<std::uint8_t, 3> rgb, pad::Family family) {
    const int glyph_w = draw_glyph(framebuffer, x, top, kHintHeight, hint_glyph(button, key), family);
    if (label.empty()) return glyph_w;
    const int text_top = top + (kHintHeight - font.line_height()) / 2;
    return glyph_w + 5 + print(framebuffer, scene, font, x + glyph_w + 5, text_top, label, rgb);
}

namespace {
// A hint at most `width` px wide: a label that does not fit beside the glyph is wrapped there
// ("Учётная запись" in a 640x480 tile). Returns the height drawn.
int draw_hint_in(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top, int width,
                 std::string_view button, std::string_view key, std::string_view label, std::array<std::uint8_t, 3> rgb, pad::Family family) {
    if (hint_width(font, button, key, label) <= width) {
        draw_hint(framebuffer, scene, font, x, top, button, key, label, rgb, family);
        return kHintHeight;
    }
    const int glyph_w = draw_glyph(framebuffer, x, top, kHintHeight, hint_glyph(button, key), family);
    int text_top = top + (kHintHeight - font.line_height()) / 2;
    for (const auto& line : wrap(font, label, width - glyph_w - 5)) {
        print(framebuffer, scene, font, x + glyph_w + 5, text_top, line, rgb);
        text_top += 16;
    }
    return std::max(kHintHeight, text_top - top);
}

// `text` wrapped into `width`, 16 px a line; returns the height drawn.
int print_in(std::vector<std::uint8_t>& framebuffer, const Scene& scene, const d2d::font::Font& font, int x, int top, int width,
             std::string_view text, std::array<std::uint8_t, 3> rgb) {
    int line_top = top;
    for (const auto& line : wrap(font, text, width)) {
        print(framebuffer, scene, font, x, line_top, line, rgb);
        line_top += 16;
    }
    return line_top - top;
}
}  // namespace

void input_pad(pad::Family family) { if (g_input) wz_input_pad(g_input, wz_family(family)); }
void input_pad_plugged(pad::Family family, bool in) {
    if (!g_input) return;
    if (in) wz_input_pad_connected(g_input, wz_family(family));
    else wz_input_pad_disconnected(g_input);
}
void input_key() { if (g_input) wz_input_key(g_input); }
void input_mouse(float dx, float dy, bool button) {
    if (!g_input) return;
    if (button) wz_input_mouse_button(g_input);
    else wz_input_mouse_moved(g_input, dx, dy);
}
bool pad_hints() { return !g_input || wz_input_hints(g_input) == 2; }

// ---- accounts -----------------------------------------------------------------

namespace {
std::vector<Account> g_accounts;
std::uint64_t g_accounts_at = 0;
bool g_accounts_dirty = true;
}

// Read again at most once a second (the pickers draw them every frame), or after a change here.
std::vector<Account> accounts() {
    if (!g_accounts_dirty && SDL_GetTicks() - g_accounts_at < 1000) return g_accounts;
    g_accounts_dirty = false;
    g_accounts_at = SDL_GetTicks();
    std::vector<Account> out;
    const auto list = parse(take(wz_accounts_list()));
    int unnamed = 0;
    for (const auto& entry : list.array) {
        Account account;
        account.id = entry["id"].str();
        account.name = entry["username"].str(entry["pending_name"].str());
        if (account.name.empty()) account.name = account.id == "primary" ? tr("player-default") : tr("player-seat", { { "seat", ++unnamed + 1 } });
        account.last_used = entry["last_used"].integer();
        account.conflict = entry["name_conflict"].truthy();
        account.order = int(out.size());
        if (!account.id.empty()) out.push_back(std::move(account));
    }
    std::ranges::stable_sort(out, std::greater<>{}, &Account::last_used);
    g_accounts = out;
    return out;
}

std::string account_name(std::string_view id) {
    for (const auto& account : accounts()) if (account.id == id) return account.name;
    return std::string(id);
}

namespace {
Json account_settings(const std::string& id) { return parse(take(wz_accounts_settings(id.c_str(), kGame))); }
std::vector<std::string> account_heroes(const Json& settings) {
    std::vector<std::string> heroes;
    for (const auto& hero : settings["heroes"].array) if (hero.type == Json::Type::String) heroes.push_back(hero.string);
    return heroes;
}
}

// ---- the worker: everything that may block on the server -----------------------

struct Couch::Worker {
    std::mutex mutex;
    std::condition_variable wake;
    std::deque<std::function<void()>> jobs;
    std::vector<std::function<void()>> done;   // to run on the main thread
    bool stop = false;
    std::thread thread;
};

Couch::Couch(const fs::path& save_dir, bool no_save) : save_dir_(save_dir), no_save_(no_save), worker_(std::make_shared<Worker>()) {
    worker_->thread = std::thread([worker = worker_] {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock lock(worker->mutex);
                worker->wake.wait(lock, [&] { return worker->stop || !worker->jobs.empty(); });
                if (worker->stop) return;
                job = std::move(worker->jobs.front());
                worker->jobs.pop_front();
            }
            job();
        }
    });
    start_sync();
}

Couch::~Couch() {
    {
        std::lock_guard lock(worker_->mutex);
        worker_->stop = true;
        worker_->jobs.clear();
    }
    worker_->wake.notify_all();
    // A request to an unreachable server may take seconds: quitting never waits for it.
    worker_->thread.detach();
}

void Couch::post(std::function<void()> job) {
    {
        std::lock_guard lock(worker_->mutex);
        worker_->jobs.push_back(std::move(job));
    }
    worker_->wake.notify_one();
}

void Couch::run_main_jobs() {
    std::vector<std::function<void()>> ready;
    {
        std::lock_guard lock(worker_->mutex);
        ready.swap(worker_->done);
    }
    for (auto& job : ready) job();
}

namespace {
std::vector<char> file_bytes(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return { std::istreambuf_iterator<char>(file), {} };
}
}

// The heroes kept for `account` on this machine (put when a game ended) into
// `dir`: when the folder lacks one (`add_missing`: the player's own folder),
// or holds an older, different copy (a co-op guest played it from another
// player's folder since). A replaced file goes to warpzone-backup/ first.
// True when `dir` changed. Blocks on the disk only.
bool Couch::refresh_kept(const std::string& account, const fs::path& dir, bool add_missing) {
    bool changed = false;
    for (const auto& save : parse(take(wz_sync_saves(account.c_str(), kGame))).array) {
        const auto name = save["name"].str(), state = save["state"].str(), local = save["local"].str();
        if (!name.ends_with(".d2s") || local.empty() || (state != "local" && state != "local_newer" && state != "synced")) continue;
        const auto kept = utf8_path(local), target = dir / name;
        std::error_code error;
        if (!fs::exists(kept, error)) continue;
        if (fs::exists(target, error)) {
            const auto kept_at = fs::last_write_time(kept, error), target_at = fs::last_write_time(target, error);
            if (error || kept_at <= target_at || file_bytes(kept) == file_bytes(target)) continue;
            fs::create_directories(dir / "warpzone-backup", error);
            fs::copy_file(target, dir / "warpzone-backup" / std::format("{}.{}", name, unix_now()), fs::copy_options::overwrite_existing, error);
        } else if (!add_missing) {
            continue;
        }
        if (fs::copy_file(kept, target, fs::copy_options::overwrite_existing, error)) {
            d2d::log::info("warpzone: {} from {}'s kept saves into {}", name, account, dir.string());
            changed = true;
        }
    }
    return changed;
}

// While the menus load: names claimed, every account's sync fetched, its saves
// compared with the cloud's. Cloud-only heroes come down; a newer cloud copy,
// or a local one never uploaded, asks first (unless that player said "always";
// offline the upload question waits for a start that reaches the server).
void Couch::start_sync() {
    if (no_save_) return;
    auto worker = worker_;
    post([this, worker, shown = save_dir_] {
        wz_string_free(wz_accounts_reconcile(nullptr));
        std::vector<std::function<void()>> results;
        bool changed = false;
        for (const auto& account : accounts()) {
            // Each account's heroes come into its own save directory.
            const auto save_dir = account_save_dir(account.id);
            if (save_dir.empty()) continue;
            const bool is_shown = save_dir == shown;
            const auto fetched = take(wz_sync_fetch(account.id.c_str(), kGame, nullptr));
            const bool online = !fetched.empty();
            if (!online) d2d::log::info("warpzone: {}'s sync is offline: {}", account.name, last_error());
            // Settings and reserved keys settle by their time; heroes are saves (below), not values.
            else if (parse(fetched)["needs_prompt"].truthy()) wz_sync_resolve(account.id.c_str(), kGame, "newest", nullptr);
            // Heroes this player played from another player's folder (a co-op guest).
            changed |= refresh_kept(account.id, save_dir, true) && is_shown;
            if (!is_shown) changed |= refresh_kept(account.id, shown, false);
            const auto status = parse(take(wz_sync_status(account.id.c_str(), kGame)));
            const bool download_always = status["prefs"]["download"].str() == "always";
            const bool upload_always = status["prefs"]["upload"].str() == "always";
            for (const auto& save : parse(take(wz_sync_saves(account.id.c_str(), kGame))).array) {
                const auto name = save["name"].str(), state = save["state"].str();
                if (!name.ends_with(".d2s")) continue;
                const auto hero = name.substr(0, name.size() - 4);
                const bool have = fs::exists(save_dir / name);
                if (state == "cloud" && !have) {
                    const auto got = parse(take(wz_sync_download_blob(account.id.c_str(), kGame, name.c_str(), nullptr)));
                    std::error_code error;
                    fs::create_directories(save_dir, error);
                    if (got.type == Json::Type::String && fs::copy_file(utf8_path(got.string), save_dir / name, fs::copy_options::skip_existing, error)) {
                        d2d::log::info("warpzone: {} came down from {}'s cloud saves", hero, account.name);
                        changed |= is_shown;
                    }
                } else if (state == "cloud_newer" || state == "conflict" || state == "cloud") {
                    if (download_always) {
                        changed |= Couch::take_cloud(account.id, name, save_dir) && is_shown;
                    } else {
                        Prompt prompt{ account.id, name, tr("cloud-save-title", { { "player", account.name } }),
                                       tr("cloud-newer", { { "hero", hero }, { "player", account.name } }), Prompt::Download };
                        results.emplace_back([this, prompt] { prompts_.push_back(prompt); });
                    }
                } else if ((state == "local_newer" || state == "local") && online) {
                    // Offline nothing could go up: no question now, it comes when a server answers.
                    if (upload_always) {
                        wz_string_free(wz_sync_upload_blob(account.id.c_str(), kGame, name.c_str(), nullptr));
                    } else {
                        Prompt prompt{ account.id, name, tr("cloud-save-title", { { "player", account.name } }),
                                       tr("cloud-upload", { { "hero", hero }, { "player", account.name } }), Prompt::Upload };
                        results.emplace_back([this, prompt] { prompts_.push_back(prompt); });
                    }
                }
            }
        }
        if (changed) results.emplace_back([this] { saves_changed = true; });
        results.emplace_back([this] { fetched_ = true; });
        std::lock_guard lock(worker->mutex);
        for (auto& result : results) worker->done.push_back(std::move(result));
    });
}

// The cloud's copy of a save into the save directory, the local one kept in
// save/warpzone-backup/ first. Blocks (worker thread).
bool Couch::take_cloud(const std::string& account, const std::string& name, const fs::path& save_dir) {
    if (wz_sync_resolve_save(account.c_str(), kGame, name.c_str(), "use_remote", nullptr) != 0) {
        d2d::log::warn("warpzone: {} not taken from the cloud: {}", name, last_error());
        return false;
    }
    std::string local;
    for (const auto& save : parse(take(wz_sync_saves(account.c_str(), kGame))).array)
        if (save["name"].str() == name) local = save["local"].str();
    if (local.empty()) return false;
    std::error_code error;
    if (fs::exists(save_dir / name)) {
        const auto backup = save_dir / "warpzone-backup";
        fs::create_directories(backup, error);
        fs::copy_file(save_dir / name, backup / std::format("{}.{}", name, unix_now()), fs::copy_options::overwrite_existing, error);
    }
    fs::create_directories(save_dir, error);
    if (!fs::copy_file(utf8_path(local), save_dir / name, fs::copy_options::overwrite_existing, error)) {
        d2d::log::warn("warpzone: {} not copied: {}", name, error.message());
        return false;
    }
    d2d::log::info("warpzone: {} taken from the cloud", name);
    return true;
}

// ---- seats' accounts ------------------------------------------------------------

namespace {
// The account choices of a seat: the accounts, then the two to add one.
constexpr const char* kNewAccount = "+new";
constexpr const char* kLinkCode = "+link";
}

void Couch::ensure_account(int seat) {
    if (!seat_account[std::size_t(seat)].empty()) return;
    const auto all = accounts();
    // The launch's players by seat, else the first account no other seat has (the most recent first).
    if (std::size_t(seat) < g_launch.players.size()) { seat_account[std::size_t(seat)] = g_launch.players[std::size_t(seat)]; return; }
    // Seat 1 plays the account whose saves are shown.
    if (seat == 0 && !g_primary.empty() && std::ranges::any_of(all, [](const Account& a) { return a.id == g_primary; })) { seat_account[0] = g_primary; return; }
    for (const auto& account : all)
        if (std::ranges::find(seat_account, account.id) == seat_account.end()) { seat_account[std::size_t(seat)] = account.id; return; }
    // More seats than accounts: a guest until the player picks "new account" or a link code.
}

void Couch::cycle_account(int seat, Scene* scene, Lobby* lobby, CharSelectUI* csu, std::string_view from) {
    auto all = accounts();
    std::ranges::sort(all, {}, &Account::order);   // a fixed order: choosing one does not reorder the rest
    std::vector<std::string> ids;
    for (const auto& account : all) ids.push_back(account.id);
    ids.emplace_back(kNewAccount);
    ids.emplace_back(kLinkCode);
    auto& current = seat_account[std::size_t(seat)];
    auto at = std::ranges::find(ids, from.empty() ? std::string_view(current) : from);   // `from`: "new account" / "link code" being typed
    // Skip accounts another seat plays.
    for (std::size_t step = 0; step < ids.size(); ++step) {
        at = at == ids.end() || std::next(at) == ids.end() ? ids.begin() : std::next(at);
        if (at->starts_with('+') || std::ranges::find(seat_account, *at) == seat_account.end()) break;
    }
    if (*at == kNewAccount || *at == kLinkCode) {
        typing_ = Typing{ seat, *at == kLinkCode, {} };
        return;
    }
    typing_.reset();
    current = *at;
    if (seat == 0) follow_seat1();
    apply_account(seat, scene, lobby, csu);
}

// Seat 1's account decides the saves: a new one's directory waits for main to
// take it (outside a game), and the launcher and the next game follow.
void Couch::follow_seat1() {
    const auto& id = seat_account[0];
    if (no_save_ || id.empty() || id == g_primary) return;
    const auto dir = account_save_dir(id);
    if (dir.empty()) return;
    wz_accounts_set_active(id.c_str());
    g_primary = id;
    next_save_dir_ = dir == save_dir_ ? fs::path{} : dir;
    d2d::log::info("warpzone: seat 1 plays {}: saves in {}", id, dir.string());
}

bool Couch::take_save_dir(fs::path& dir) {
    if (next_save_dir_.empty()) return false;
    save_dir_ = std::exchange(next_save_dir_, {});
    dir = save_dir_;
    reapply_ = true;
    saves_changed = false;
    // The seats' newer kept heroes into it (as at the start).
    auto worker = worker_;
    std::vector<std::string> ids;
    for (const auto& account : accounts()) ids.push_back(account.id);
    post([this, worker, ids, shown = save_dir_, owner = g_primary] {
        bool changed = false;
        for (const auto& id : ids) changed |= refresh_kept(id, shown, id == owner);
        if (!changed) return;
        std::lock_guard lock(worker->mutex);
        worker->done.emplace_back([this] { saves_changed = true; });
    });
    return true;
}

void Couch::hero_deleted(const std::string& hero) {
    if (no_save_ || g_primary.empty()) return;
    wz_sync_delete_blob(g_primary.c_str(), kGame, hero_file(hero).c_str(), 0);   // this machine's copy; the cloud's stays
}

// The account's player settings at once: its last hero is the seat's pick.
void Couch::apply_account(int seat, Scene* scene, Lobby* lobby, CharSelectUI* csu) {
    if (!scene) return;
    const auto hero = account_settings(seat_account[std::size_t(seat)])["hero"].str();
    if (hero.empty()) return;
    const auto found = std::ranges::find(scene->saves, hero, &d2d::d2s::Header::name);
    if (found == scene->saves.end()) return;
    const int index = int(found - scene->saves.begin());
    if (seat == 0 && csu) {
        csu->selected = index;
        csu->scroll = std::clamp(index / 2 * 2 - 4, 0, std::max(0, int(scene->saves.size()) - 8));
    } else if (lobby) {
        const auto lobby_seat = std::ranges::find(lobby->seats, seat, &Lobby::Seat::seat);
        if (lobby_seat == lobby->seats.end() || index == csu->selected) return;
        if (std::ranges::any_of(lobby->seats, [&](const Lobby::Seat& other) { return &other != &*lobby_seat && other.choice && other.choice->save == index; })) return;
        lobby_seat->choice = RosterChoice{ index, 0, {} };
        lobby_seat->chosen = hero;
        lobby_seat->roster.reset();
    }
}

void Couch::text(std::string_view typed, bool backspace) {
    if (!typing_) return;
    if (backspace && !typing_->text.empty()) typing_->text.pop_back();
    for (const char c : typed)
        if (typing_->text.size() < 24 && (std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || (typing_->link && c == ' ')))
            typing_->text += c;
}

void Couch::finish_typing() {
    if (!typing_ || typing_->text.empty()) return;
    const int seat = typing_->seat;
    if (typing_->link) {
        // Blocks on the server: off the frame. The account joins the machine, then the seat.
        const std::string code = typing_->text;
        auto worker = worker_;
        post([this, worker, code, seat] {
            const auto linked = parse(take(wz_accounts_link(code.c_str(), nullptr)));
            const auto id = linked["id"].str();
            const auto error = id.empty() ? last_error() : std::string{};
            std::lock_guard lock(worker->mutex);
            worker->done.emplace_back([this, id, error, seat] {
                g_accounts_dirty = true;
                if (!id.empty()) seat_account[std::size_t(seat)] = id;
                if (!id.empty() && seat == 0) follow_seat1();
                else prompts_.push_back({ {}, {}, tr("link-code-title"), tr("link-code-failed", { { "error", error } }), Prompt::Notice });
            });
        });
    } else {
        const auto made = parse(take(wz_accounts_create(typing_->text.c_str())));
        g_accounts_dirty = true;
        if (made["id"].str().empty()) prompts_.push_back({ {}, {}, tr("new-account-title"), tr("new-account-failed", { { "error", last_error() } }), Prompt::Notice });
        if (const auto id = made["id"].str(); !id.empty()) {
            seat_account[std::size_t(seat)] = id;
            if (seat == 0) follow_seat1();
            post([] { wz_string_free(wz_accounts_reconcile(nullptr)); });   // the name claimed when a server answers
        }
    }
    typing_.reset();
}

void Couch::remember_hero(int seat, const std::string& hero) {
    const auto& id = seat_account[std::size_t(seat)];
    if (id.empty() || hero.empty()) return;
    auto heroes = account_heroes(account_settings(id));
    if (std::ranges::find(heroes, hero) == heroes.end()) heroes.push_back(hero);
    std::string list;
    for (const auto& name : heroes) list += (list.empty() ? "" : ",") + quote(name);
    wz_accounts_set_settings(id.c_str(), kGame, std::format("{{\"hero\":{},\"heroes\":[{}]}}", quote(hero), list).c_str());
    wz_accounts_touch(id.c_str());
}

// A played hero's save into its account's saves; uploaded at once with
// "always", else offered on character select.
void Couch::put_hero(const std::string& account, const std::string& hero, int level, int cls, bool ask) {
    if (no_save_ || account.empty() || hero.empty()) return;
    const auto path = save_dir_ / hero_file(hero);
    if (!fs::exists(path)) return;
    const auto meta = std::format("{{\"title\":{},\"progress\":{}}}", quote(hero), quote(std::format("Level {} {}", level, class_word(cls))));
    if (wz_sync_put_blob(account.c_str(), kGame, hero_file(hero).c_str(), path_utf8(path).c_str(), meta.c_str()) != 0) {
        d2d::log::warn("warpzone: {} not kept for {}: {}", hero, account, last_error());
        return;
    }
    const auto status = parse(take(wz_sync_status(account.c_str(), kGame)));
    if (status["prefs"]["upload"].str() == "always") {
        post([account, hero] { wz_string_free(wz_sync_upload_blob(account.c_str(), kGame, hero_file(hero).c_str(), nullptr)); });
        return;
    }
    if (!ask || std::ranges::any_of(prompts_, [&](const Prompt& p) { return p.account == account && p.save == hero_file(hero); })) return;
    prompts_.push_back({ account, hero_file(hero), tr("cloud-save-title", { { "player", account_name(account) } }),
                         tr("cloud-upload", { { "hero", hero }, { "player", account_name(account) } }), Prompt::Upload });
}

// ---- the game's party -----------------------------------------------------------

namespace {
struct Member { int seat = 0; std::string hero; int level = 0, cls = 0; bool present = true; };
std::vector<Member> party_of(const ClientSession& session) {
    std::vector<Member> out;
    out.push_back({ 0, session.hero.character.name, session.hero.character.header.level, session.hero.character.header.cls });
    for (const auto& coop : session.coop) {
        Member member{ coop.seat };
        if (coop.id > 0)
            for (const auto& player : session.world.players)
                if (player && player->id == coop.id) {
                    member.hero = player->character.name;
                    member.level = player->character.header.level;
                    member.cls = player->character.header.cls;
                }
        out.push_back(member);
    }
    std::ranges::sort(out, {}, &Member::seat);
    return out;
}

std::string warp_key(std::vector<std::string> ids) {
    std::ranges::sort(ids);
    std::string csv;
    for (const auto& id : ids) csv += (csv.empty() ? "" : ",") + id;
    std::string buffer(128, '\0');
    const auto size = wz_warp_player_set_key(csv.c_str(), buffer.data(), buffer.size());
    buffer.resize(std::min(size, buffer.size()));
    return buffer;
}

fs::path party_file() { return g_user_dir / "warpzone-party.txt"; }
}

void Couch::note_party(const ClientSession& session) {
    if (session.spectating) return;   // the watched heroes are other players'
    for (const auto& member : party_of(session)) {
        if (member.seat < 0 || member.seat >= 4 || member.hero.empty()) continue;
        ensure_account(member.seat);
        if (party_[std::size_t(member.seat)] != member.hero) {
            party_[std::size_t(member.seat)] = member.hero;
            remember_hero(member.seat, member.hero);
        }
    }
}

void Couch::game_started(const ClientSession& session, const Lobby& lobby) {
    (void)lobby;
    party_ = {};
    boss_hero_ = {};
    note_party(session);
}

// The kit achievements (components/couch/achievements.hpp): each seat's hero
// looked at twice a second; what its quests and level earn goes to the seat's
// account (libwarpzone journals it and sends it when a server answers). A boss
// that falls while two or more heroes are in the game earns the group ones for
// the heroes it fell for. Guests (no account) earn nothing. New ones show for
// a few seconds at the top of the screen.
void Couch::achievements(const ClientSession& session, std::uint32_t now_ms) {
    if (session.spectating) return;   // a spectator earns nothing (kit.md "Spectators")
    namespace ach = d2d::couch::achievements;
    const int heroes = int(std::ranges::count_if(session.world.players, [](const auto& player) { return player != nullptr; }));
    const auto unlock = [&](int seat, const std::string& account, std::string_view id) {
        if (!unlocked_.insert(account + '\n' + std::string(id)).second) return;
        if (wz_achievement_unlock(kGame, account.c_str(), std::string(id).c_str()) != 1) return;
        for (const auto& def : ach::kAll)
            if (def.id == id) toasts_.push_back({ seat, tr(std::format("ach-{}", def.id)), now_ms + 5000 });
        d2d::log::info("warpzone: player {} earned achievement {}", seat + 1, id);
    };
    const auto look = [&](int seat, const World::Player& player) {
        const auto& account = seat_account[std::size_t(seat)];
        if (account.empty()) return;
        ach::Hero hero{ player.character.header.quests, int(player.character.stats.get(d2d::d2s::kLevel)) };
        for (const auto id : ach::earned(hero)) unlock(seat, account, id);
        const auto mask = ach::bosses(hero);
        auto& [name, before] = boss_hero_[std::size_t(seat)];
        if (name == player.character.name)
            for (const auto id : ach::together(before, mask, heroes)) unlock(seat, account, id);
        name = player.character.name;
        before = mask;
    };
    look(0, session.hero);
    for (const auto& coop : session.coop)
        if (coop.seat > 0 && coop.seat < 4 && coop.id > 0)
            for (const auto& player : session.world.players)
                if (player && player->id == coop.id) look(coop.seat, *player);
    std::erase_if(toasts_, [&](const Toast& toast) { return toast.until_ms < now_ms; });
}

// The game ended: every hero played into its player's saves, the party's warp
// state (who played whom, at which difficulty) for the next warp.
void Couch::game_ended(const ClientSession& session) {
    const bool restart = mode_difficulty_ >= 0;   // the mode page's restart: no upload question in between (asked at the next quit)
    std::vector<std::string> ids, heroes;
    for (int seat = 0; seat < 4; ++seat) {
        const auto& hero = party_[std::size_t(seat)];
        if (hero.empty()) continue;
        ids.push_back(seat_account[std::size_t(seat)]);
        heroes.push_back(hero);
    }
    for (const auto& member : party_of(session))
        if (member.seat >= 0 && member.seat < 4 && !party_[std::size_t(member.seat)].empty())
            put_hero(seat_account[std::size_t(member.seat)], party_[std::size_t(member.seat)], member.level, member.cls, !restart);
    // Partners who left earlier: their saves are on disk too.
    for (int seat = 1; seat < 4; ++seat)
        if (!party_[std::size_t(seat)].empty() && std::ranges::none_of(party_of(session), [&](const Member& m) { return m.seat == seat; }))
            put_hero(seat_account[std::size_t(seat)], party_[std::size_t(seat)], 0, -1, !restart);
    // The mode page picked another difficulty: warp straight back in on it.
    const int difficulty = mode_difficulty_ >= 0 ? mode_difficulty_ : session.hero.character.header.active_difficulty();
    if (mode_difficulty_ >= 0 && !ids.empty()) { warp_stage_ = 0; warp_since_ = 0; }
    mode_difficulty_ = -1;
    if (ids.empty()) return;
    const auto& lead = ids.front();
    std::string accounts_list, heroes_list;
    for (const auto& id : ids) accounts_list += (accounts_list.empty() ? "" : ",") + quote(id);
    for (const auto& hero : heroes) heroes_list += (heroes_list.empty() ? "" : ",") + quote(hero);
    // _wz.warp: one entry per player set, the others kept.
    const auto key = warp_key(ids);
    const auto state = parse(take(wz_sync_get(lead.c_str(), kGame, "_wz.warp")));
    std::string merged = "{";
    for (const auto& [other, value] : state.object)
        if (other != key) merged += quote(other) + ":" + dump(value) + ",";
    merged += std::format("{}:{{\"mode\":\"coop\",\"settings\":{{\"difficulty\":{}}},\"save\":[{}],\"accounts\":[{}],\"updated_at\":{}}}}}",
                          quote(key), difficulty, heroes_list, accounts_list, unix_now());
    wz_sync_set(lead.c_str(), kGame, "_wz.warp", merged.c_str(), 1);
    std::ofstream(party_file()) << [&] { std::string csv; for (const auto& id : ids) csv += id + "\n"; return csv; }();
    party_ = {};
}

namespace {
struct Binding { std::string action, label, button, key; bool hold = false; };
std::uint32_t g_hold_ms = 800;   // the kit's hold_ms: how long a held action is held
const std::vector<Binding>& menu_bindings() {
    static const std::vector<Binding> bindings = [] {
        std::vector<Binding> out;
        std::string buffer(4096, '\0');
        const auto size = wz_warp_menu_bindings_json(buffer.data(), buffer.size());
        const auto json = parse(std::string_view(buffer.data(), std::min(size, buffer.size())));
        for (const auto& entry : json["bindings"].array)
            out.push_back({ entry["action"].str(), entry["label"].str(), entry["button"].str(), entry["key"].str(), entry["hold"].truthy() });
        if (const auto ms = json["hold_ms"].integer(0); ms > 0) g_hold_ms = std::uint32_t(ms);
        return out;
    }();
    return bindings;
}
// The party's highest difficulty open to every hero in the game (the mode page).
int party_top_difficulty(const ClientSession& session) {
    int top = top_difficulty(session.hero.character.header);
    for (const auto& coop : session.coop)
        if (coop.id > 0)
            for (const auto& player : session.world.players)
                if (player && player->id == coop.id) top = std::min(top, top_difficulty(player->character.header));
    return std::max(top, 0);
}
constexpr std::array<const char*, 3> kDifficultyNames{ "Normal", "Nightmare", "Hell" };   // the log's
std::string difficulty_word(int difficulty) {
    static constexpr std::array<const char*, 3> kKeys{ "difficulty-normal", "difficulty-nightmare", "difficulty-hell" };
    return tr(kKeys[std::size_t(std::clamp(difficulty, 0, 2))]);
}
// A hero name from an account name: its letters (one - or _ inside), 2..15 long.
std::string hero_name_for(std::string_view account) {
    std::string name;
    for (const char c : account) {
        if (name.size() >= 15) break;
        if (d2d::d2s::character_name_allows(name, c)) name.push_back(c);
    }
    while (!name.empty() && (name.back() == '-' || name.back() == '_')) name.pop_back();
    return d2d::d2s::valid_character_name(name) ? name : std::string("Hero");
}
const Binding* binding(std::string_view action) {
    for (const auto& b : menu_bindings()) if (b.action == action) return &b;
    return nullptr;
}
}

// ---- warp: straight into the game ----------------------------------------------

void Couch::warp_start(Frame& f) {
    if (!g_launch.warp || warp_stage_ >= 3 || !f.scene) return;
    if (f.screen != Screen::CharSelect) {
        if (f.screen == Screen::InGame) warp_stage_ = 3;
        return;
    }
    if (warp_stage_ == 0) {
        if (warp_since_ == 0) warp_since_ = f.now_ms;
        if (f.now_ms - warp_since_ < 1500 || !fetched_) return;   // the pads opened, the cloud saves in
        if (f.now_ms - warp_since_ < 1500 + 4000 && !fetched_) return;
        // The players: the launch's, else the last party's on this machine, else player 1 alone.
        std::vector<std::string> players = g_launch.players;
        if (players.empty()) {
            std::ifstream in(party_file());
            for (std::string line; std::getline(in, line);) if (!line.empty()) players.push_back(line);
        }
        if (players.empty()) players.emplace_back("primary");
        for (std::size_t seat = 0; seat < players.size() && seat < 4; ++seat) seat_account[seat] = players[seat];
        const auto state = parse(take(wz_sync_get(players.front().c_str(), kGame, "_wz.warp")))[warp_key(players)];
        warp_heroes_.clear();
        for (const auto& hero : state["save"].array) warp_heroes_.push_back(hero.str());
        warp_difficulty_ = int(state["settings"]["difficulty"].integer(-1));
        for (std::size_t seat = warp_heroes_.size(); seat < players.size() && seat < 4; ++seat)
            warp_heroes_.push_back(account_settings(players[seat])["hero"].str());
        const auto lead = std::ranges::find(f.scene->saves, warp_heroes_.empty() ? std::string{} : warp_heroes_.front(), &d2d::d2s::Header::name);
        int pick = lead == f.scene->saves.end() ? -1 : int(lead - f.scene->saves.begin());
        // No hero to resume (the first warp): the newest hero in the folder, else a new one
        // named after player 1's account, like a new game with the default settings.
        if (pick < 0 && !f.scene->saves.empty()) {
            pick = 0;
            d2d::log::info("warpzone: warp has no last hero; playing the newest, {}", f.scene->saves.front().name);
        }
        if (pick < 0 && f.new_hero) {
            const auto name = hero_name_for(account_name(players.front()));
            pick = f.new_hero(name);
            d2d::log::info("warpzone: warp with no hero: {} {}", pick >= 0 ? "made" : "could not make", name);
        }
        if (pick < 0) {
            d2d::log::info("warpzone: warp has no hero to resume; character select stays");
            warp_stage_ = 3;
            return;
        }
        if (warp_heroes_.empty()) warp_heroes_.emplace_back();
        warp_heroes_.front() = f.scene->saves[std::size_t(pick)].name;
        f.csu.selected = pick;
        warp_stage_ = 1;
        return;
    }
    if (warp_stage_ == 1) {   // the lobby took player 1's pick last frame: the partners' now, then play
        for (auto& lobby_seat : f.lobby.seats) {
            const auto seat = std::size_t(lobby_seat.seat);
            if (seat >= warp_heroes_.size()) continue;
            const auto found = std::ranges::find(f.scene->saves, warp_heroes_[seat], &d2d::d2s::Header::name);
            if (found == f.scene->saves.end() || int(found - f.scene->saves.begin()) == f.csu.selected) continue;
            lobby_seat.choice = RosterChoice{ int(found - f.scene->saves.begin()), 0, {} };
            lobby_seat.chosen = warp_heroes_[seat];
            lobby_seat.roster.reset();
        }
        f.keys.push_back(SDLK_RETURN);
        warp_stage_ = 2;
        return;
    }
    if (warp_stage_ == 2 && f.csu.pick_difficulty) {   // past Normal: the difficulty last played
        const auto& header = f.scene->saves[std::size_t(std::clamp(f.csu.selected, 0, int(f.scene->saves.size()) - 1))];
        int difficulty = warp_difficulty_ >= 0 ? warp_difficulty_ : header.active_difficulty();
        if (difficulty == 2 && !f.csu.hell_open) difficulty = 1;
        static constexpr std::array<SDL_Keycode, 3> kKeys{ SDLK_R, SDLK_N, SDLK_H };
        f.keys.push_back(kKeys[std::size_t(std::clamp(difficulty, 0, 2))]);
        warp_stage_ = 3;
    }
}

void Couch::switch_game(const std::string& to, ClientSession& session) {
    // Everyone saved first, as Save and Exit does; then the next game starts with the same players.
    (void)session.save();
    std::string players;
    for (int seat = 0; seat < 4; ++seat) {
        if (party_[std::size_t(seat)].empty() || seat_account[std::size_t(seat)].empty()) continue;
        players += std::format("{}{{\"account\":{},\"device\":{},\"seat\":{}}}", players.empty() ? "" : ",", quote(seat_account[std::size_t(seat)]),
                               quote(seat == 0 && last_pad_[0] < 0 ? "keyboard" : std::format("pad#{}", last_pad_[std::size_t(seat)])), seat);
    }
    game_ended(session);
    if (wz_warp_switch(kGame, to.c_str(), ("[" + players + "]").c_str(), "null") == 0) quit_now = true;
    else prompts_.push_back({ {}, {}, tr("switch-game-title"), tr("switch-failed", { { "game", to }, { "error", last_error() } }), Prompt::Notice });
}

// ---- every frame -------------------------------------------------------------------

namespace {
using Pads = std::vector<std::pair<int, pad::Sample>>;
bool any_held(const pad::Sample& sample) {
    return std::ranges::any_of(sample.held, [](bool b) { return b; }) || sample.left_trigger > 0.3f || sample.right_trigger > 0.3f;
}
bool has_key(const std::vector<SDL_Keycode>& keys, SDL_Keycode key) { return std::ranges::find(keys, key) != keys.end(); }

pad::Button button_of(std::string_view name) {
    if (name == "south") return pad::Button::South;
    if (name == "east") return pad::Button::East;
    if (name == "west") return pad::Button::West;
    if (name == "north") return pad::Button::North;
    if (name == "rb") return pad::Button::RightShoulder;
    if (name == "lb") return pad::Button::LeftShoulder;
    if (name == "menu") return pad::Button::Start;
    if (name == "view") return pad::Button::Back;
    return pad::Button::Count;
}
SDL_Keycode key_of(std::string_view name) {
    if (name == "key:esc") return SDLK_ESCAPE;
    if (name == "key:enter") return SDLK_RETURN;
    if (name.starts_with("key:") && name.size() == 5) return SDL_Keycode(std::tolower(static_cast<unsigned char>(name[4])));
    return SDLK_UNKNOWN;
}
}

void Couch::key_event(SDL_Keycode key, bool down) {
    if (key == SDLK_UNKNOWN) { keys_held_.clear(); return; }
    std::erase(keys_held_, key);
    if (down) keys_held_.push_back(key);
}

void Couch::frame(Frame& f) {
    ++frames_;
    run_main_jobs();
    // The pads as they are, and which buttons went down this frame.
    Pads pads;
    for (const auto& pad : f.gamepads.pads()) pads.emplace_back(int(pad.id), f.gamepads.raw(pad.id));
    std::vector<std::pair<int, std::array<bool, std::size_t(pad::Button::Count)>>> pressed;
    for (const auto& [id, sample] : pads) {
        std::array<bool, std::size_t(pad::Button::Count)> down{};
        const auto before = std::ranges::find(held_, id, &decltype(held_)::value_type::first);
        for (std::size_t b = 0; b < down.size(); ++b) {
            const bool now = b == std::size_t(pad::Button::LeftTrigger) ? sample.left_trigger > 0.5f
                           : b == std::size_t(pad::Button::RightTrigger) ? sample.right_trigger > 0.5f : sample.held[b];
            down[b] = now && (before == held_.end() || !before->second[b]);
        }
        pressed.emplace_back(id, down);
    }
    down_ = pressed;
    held_.clear();
    for (const auto& [id, sample] : pads) {
        std::array<bool, std::size_t(pad::Button::Count)> now{};
        for (std::size_t b = 0; b < now.size(); ++b)
            now[b] = b == std::size_t(pad::Button::LeftTrigger) ? sample.left_trigger > 0.5f
                   : b == std::size_t(pad::Button::RightTrigger) ? sample.right_trigger > 0.5f : sample.held[b];
        held_.emplace_back(id, now);
    }
    const auto press = [&](pad::Button button) -> int {   // the pad that pressed it, or -1
        for (const auto& [id, down] : pressed) if (button < pad::Button::Count && down[std::size_t(button)]) return id;
        return -1;
    };

    // A game begins or ends.
    if (f.screen == Screen::InGame && prev_screen_ != Screen::InGame) { game_started(f.session, f.lobby); lost_.clear(); last_pad_ = { -1, -1, -1, -1 }; }
    if (f.screen != Screen::InGame && prev_screen_ == Screen::InGame) { game_ended(f.session); menu_ = {}; lost_.clear(); }
    if (f.screen == Screen::InGame && frames_ % 30 == 0) { note_party(f.session); achievements(f.session, f.now_ms); }
    prev_screen_ = f.screen;
    if (f.screen == Screen::CharSelect && f.scene) for (int seat = 0; seat < 4; ++seat) if (seat == 0 || std::ranges::find(f.lobby.seats, seat, &Lobby::Seat::seat) != f.lobby.seats.end()) ensure_account(seat);
    // Another account's folder came in: the seats' picks are its heroes now.
    if (reapply_ && f.screen == Screen::CharSelect && f.scene) {
        reapply_ = false;
        for (auto& seat : f.lobby.seats) { seat.choice.reset(); seat.chosen.clear(); seat.roster.reset(); }
        apply_account(0, f.scene, &f.lobby, &f.csu);
        f.lobby.lead_save = f.csu.selected;   // the partners' picks below are against it
        for (int seat = 1; seat < 4; ++seat) if (!seat_account[std::size_t(seat)].empty()) apply_account(seat, f.scene, &f.lobby, &f.csu);
    }
    if (prompts_.empty() && typing_ == std::nullopt) warp_start(f);

    // A controller lost in a co-op game: the game pauses on the warp menu (resilient play).
    if (f.screen == Screen::InGame && f.coop_game) {
        for (int seat = 0; seat < 4; ++seat) {
            const int pad = f.seat_pad(seat);
            if (pad == -2 && last_pad_[std::size_t(seat)] >= 0) {
                const auto line = std::format("Player {}'s controller disconnected", seat + 1);
                if (std::ranges::find(lost_, seat) == lost_.end()) lost_.push_back(seat);
                if (!menu_.open) menu_.for_loss = true;   // opened by the loss: closes again when it is back
                menu_.open = true;
                menu_.page = 0;
                menu_.reason = line;
                d2d::log::info("warpzone: {}: paused", line);
            }
            if (pad >= 0 && last_pad_[std::size_t(seat)] == -2) std::erase(lost_, seat);
            last_pad_[std::size_t(seat)] = pad;
        }
        if (lost_.empty() && menu_.reason.ends_with("disconnected")) {
            menu_.reason.clear();
            // Every lost controller back: a pause the loss opened lifts by itself.
            if (menu_.for_loss && menu_.page == 0) { menu_.open = false; d2d::log::info("warpzone: controllers back: resumed"); }
            menu_.for_loss = false;
        }
    }

    // A pending Esc for the game's own menu (the mode page's "Game menu").
    bool opened_now = false;   // the START that opened it does not resume it too
    if (pass_esc_ && !release_wait_) { f.keys.push_back(SDLK_ESCAPE); pass_esc_ = false; prev_screen_ = f.screen; }
    else if (g_launch.warp && f.screen == Screen::InGame && !menu_.open && f.session.focus_free() && !f.session.coop_typing()) {
        // Warp mode: START / Esc opens the warp menu where the game's menu would open.
        const bool esc = has_key(f.keys, SDLK_ESCAPE);
        int start_pad = press(pad::Button::Start);
        if (start_pad >= 0 && !f.coop_game) start_pad = f.gamepads.primary() && int(f.gamepads.primary()->id) == start_pad ? start_pad : -1;
        if (esc || start_pad >= 0) {
            std::erase(f.keys, SDLK_ESCAPE);
            menu_ = {};
            menu_.open = true;
            opened_now = true;
        }
    }

    // Character select: each seat's account. View on a seat's pad (Tab on the keyboard) steps it.
    const bool was_typing = typing_.has_value();   // the step that opened the typing is not its next step too
    if (f.screen == Screen::CharSelect && f.scene && !typing_ && prompts_.empty()) {
        if (has_key(f.keys, SDLK_TAB)) cycle_account(0, f.scene, &f.lobby, &f.csu);
        if (const int pad = press(pad::Button::Back); pad >= 0) {
            int seat = -1;
            if (const auto lobby_seat = std::ranges::find(f.lobby.seats, pad, &Lobby::Seat::pad); lobby_seat != f.lobby.seats.end()) seat = lobby_seat->seat;
            else if (const auto* primary = f.gamepads.primary(); primary && int(primary->id) == pad) seat = 0;
            else {   // player 1's pad in the lobby: the first external one
                for (const auto& p : f.gamepads.pads()) if (!p.built_in) { if (int(p.id) == pad) seat = 0; break; }
            }
            if (seat >= 0) cycle_account(seat, f.scene, &f.lobby, &f.csu);
        }
    }

    // Typing an account's name or a link code: Enter takes it, Esc drops it.
    if (typing_) {
        if (has_key(f.keys, SDLK_RETURN) || has_key(f.keys, SDLK_KP_ENTER) || press(pad::Button::South) >= 0) finish_typing();
        else if (was_typing && (has_key(f.keys, SDLK_ESCAPE) || has_key(f.keys, SDLK_TAB) || press(pad::Button::East) >= 0 || press(pad::Button::Back) >= 0)) {
            const int seat = typing_->seat;
            const std::string from = typing_->link ? kLinkCode : kNewAccount;
            typing_.reset();
            // View (Tab) steps on past it, round to the first account.
            if (press(pad::Button::Back) >= 0 || has_key(f.keys, SDLK_TAB)) cycle_account(seat, f.scene, &f.lobby, &f.csu, from);
        }
        f.keys.clear();
    }

    const bool menu_was_open = menu_.open;   // the key that closes it (Esc, Enter) is the menu's too, not the game's
    if (menu_.open && !opened_now) menu_input(f, pads);
    else if (!prompts_.empty() && f.screen != Screen::InGame && f.screen != Screen::Video) prompt_input(f, pads);
    (void)press;

    const bool overlay = menu_.open || menu_was_open || (!prompts_.empty() && f.screen != Screen::InGame && f.screen != Screen::Video) || typing_.has_value();
    if (overlay) {
        f.keys.clear();
        f.mouse.press_this_frame = f.mouse.release_this_frame = f.mouse.rpress_this_frame = false;
        release_wait_ = true;
    } else if (release_wait_) {
        release_wait_ = std::ranges::any_of(pads, [](const auto& entry) { return any_held(entry.second); });
    }
    // The press that answered a question lets go on the screen below: its
    // release (a button there, a hero) is the question's too.
    if (pointer_wait_ && !overlay) {
        if (f.mouse.release_this_frame || !f.mouse.down) pointer_wait_ = false;
        f.mouse.press_this_frame = f.mouse.release_this_frame = false;
    }
    modal_ = overlay || release_wait_;
    f.gamepads.muted = modal_;
    f.session.couch_paused = menu_.open;
}

void Couch::menu_input(Frame& f, const Pads& pads) {
    const auto& down = down_;
    const auto pressed = [&](std::string_view action, int* by = nullptr) {
        const auto* b = binding(action);
        if (!b) return false;
        if (const auto key = key_of(b->key); key != SDLK_UNKNOWN && has_key(f.keys, key)) return true;
        const auto button = button_of(b->button);
        for (const auto& [id, edge] : down) if (button < pad::Button::Count && edge[std::size_t(button)]) { if (by) *by = id; return true; }
        return false;
    };
    const auto button_down = [&](pad::Button button) {
        for (const auto& [id, edge] : down) if (edge[std::size_t(button)]) return id;
        return -1;
    };
    const auto back = has_key(f.keys, SDLK_ESCAPE) || button_down(pad::Button::East) >= 0;
    const int step = (has_key(f.keys, SDLK_RIGHT) || has_key(f.keys, SDLK_DOWN) || button_down(pad::Button::DpadRight) >= 0 || button_down(pad::Button::DpadDown) >= 0 ? 1 : 0)
                   - (has_key(f.keys, SDLK_LEFT) || has_key(f.keys, SDLK_UP) || button_down(pad::Button::DpadLeft) >= 0 || button_down(pad::Button::DpadUp) >= 0 ? 1 : 0);
    // A pad without a seat: Start joins (any page), as outside the menu.
    if (f.coop_game)
        if (const int pad = button_down(pad::Button::Start); pad >= 0) {
            bool seated = false;
            for (int seat = 0; seat < 4; ++seat) seated |= f.seat_pad(seat) == pad;
            if (!seated && f.join_pad) { f.join_pad(pad); return; }
        }
    if (menu_.page == 1) {   // Players
        menu_.pick = std::clamp(menu_.pick + step, 0, 3);
        if (back || button_down(pad::Button::RightShoulder) >= 0) { menu_.page = 0; return; }
        if (has_key(f.keys, SDLK_A) || button_down(pad::Button::West) >= 0) cycle_account(menu_.pick, nullptr, nullptr, nullptr);
        if ((has_key(f.keys, SDLK_D) || button_down(pad::Button::North) >= 0) && f.seat_pad(menu_.pick) == -2 && f.drop_seat) {
            f.drop_seat(menu_.pick);
            std::erase(lost_, menu_.pick);
        }
        return;
    }
    if (menu_.page == 3) {   // Game mode: the difficulty (the game restarts on it), the view, or the game's own menu
        const int top = party_top_difficulty(f.session);
        const int current = f.session.hero.character.header.active_difficulty();
        menu_.pick = std::clamp(menu_.pick + step, 0, 4);
        if (back) { menu_.page = 0; return; }
        if (has_key(f.keys, SDLK_RETURN) || has_key(f.keys, SDLK_KP_ENTER) || button_down(pad::Button::South) >= 0) {
            if (menu_.pick == 4) { menu_.open = false; pass_esc_ = true; return; }
            if (menu_.pick == 3) { f.session.set_split_view(!f.session.split_view); return; }   // shared ⇄ split, the menu stays
            if (menu_.pick > top) return;   // not open to every hero here
            if (menu_.pick == current) { menu_.open = false; return; }
            mode_difficulty_ = menu_.pick;
            d2d::log::info("warpzone: mode: {} - the game restarts", kDifficultyNames[std::size_t(menu_.pick)]);
            f.session.world.game_closed = true;   // saved, back to character select, and warped in again
            menu_ = {};
        }
        return;
    }
    if (menu_.page == 2) {   // Switch game
        const auto games = parse(menu_.switch_list_json);
        std::vector<const Json*> others;
        for (const auto& game : games.array) if (game["id"].str() != kGame) others.push_back(&game);
        menu_.pick = std::clamp(menu_.pick + step, 0, std::max(0, int(others.size()) - 1));
        if (back) { menu_.page = 0; return; }
        if ((has_key(f.keys, SDLK_RETURN) || button_down(pad::Button::South) >= 0) && !others.empty()) switch_game((*others[std::size_t(menu_.pick)])["id"].str(), f.session);
        return;
    }
    // The warp menu itself; quitting is held (hold_ms), not pressed.
    bool start_again = has_key(f.keys, SDLK_RETURN) || has_key(f.keys, SDLK_KP_ENTER);   // Resume: START again too, Enter on the keyboard
    if (const int pad = button_down(pad::Button::Start); pad >= 0)
        for (int seat = 0; seat < 4; ++seat) start_again |= f.seat_pad(seat) == pad || (seat == 0 && !f.coop_game);
    if (pressed("resume") || start_again) { menu_.open = false; return; }
    if (pressed("change_mode")) { menu_.page = 3; menu_.pick = std::clamp(f.session.hero.character.header.active_difficulty(), 0, 2); return; }
    if (pressed("players") || has_key(f.keys, SDLK_P)) { menu_.page = 1; menu_.pick = 0; return; }
    if (pressed("switch_game")) {
        menu_.page = 2; menu_.pick = 0;
        if (!menu_.listing) {
            menu_.listing = true;
            auto worker = worker_;
            post([this, worker] {
                std::string buffer(65536, '\0');
                const auto size = wz_warp_switchable_json(kGame, nullptr, buffer.data(), buffer.size());
                buffer.resize(std::min(size, buffer.size()));
                std::lock_guard lock(worker->mutex);
                worker->done.emplace_back([this, buffer] { menu_.switch_list_json = buffer; menu_.listing = false; });
            });
        }
        return;
    }
    // Held, on a pad or the keyboard alike, with the ring filling.
    const auto* quit = binding("quit_to_menu");
    bool quit_held = false;
    if (quit) {
        if (const auto key = key_of(quit->key); key != SDLK_UNKNOWN) quit_held = std::ranges::find(keys_held_, key) != keys_held_.end();
        if (const auto button = button_of(quit->button); button < pad::Button::Count)
            for (const auto& [id, sample] : pads) quit_held |= sample.held[std::size_t(button)];
    }
    if (!quit_held) { menu_.hold_since = 0; menu_.hold = 0; return; }
    if (menu_.hold_since == 0) menu_.hold_since = std::max<std::uint32_t>(f.now_ms, 1);
    menu_.hold = std::min(1.f, float(f.now_ms - menu_.hold_since) / float(g_hold_ms));
    if (f.now_ms - menu_.hold_since >= g_hold_ms) {
        d2d::log::info("warpzone: quit to menu (held)");
        f.session.world.game_closed = true;   // saved, everyone back to character select
        menu_ = {};
    }
}

void Couch::prompt_input(Frame& f, const Pads& pads) {
    int choice = -1;   // 0 yes, 1 always, 2 no
    (void)pads;
    for (const auto& [id, edge] : down_) {
        if (edge[std::size_t(pad::Button::South)]) choice = 0;
        if (edge[std::size_t(pad::Button::West)]) choice = 1;
        if (edge[std::size_t(pad::Button::East)]) choice = 2;
    }
    if (has_key(f.keys, SDLK_RETURN) || has_key(f.keys, SDLK_Y)) choice = 0;
    if (has_key(f.keys, SDLK_A)) choice = 1;
    if (has_key(f.keys, SDLK_ESCAPE) || has_key(f.keys, SDLK_N)) choice = 2;
    // A click or a tap on an answer (the hints draw() placed): touch has no keys.
    if (f.mouse.press_this_frame)
        for (int i = 0; i < 3; ++i) {
            const auto& [x, y, w, h] = prompt_hits_[std::size_t(i)];
            if (w > 0 && f.mouse.x >= x && f.mouse.x < x + w && f.mouse.y >= y && f.mouse.y < y + h) { choice = i; pointer_wait_ = true; }
        }
    if (choice < 0) return;
    // Esc that said "not now" is the question's, not the screen's below (it
    // would leave character select for the title too). Enter still goes on to
    // OK, as before.
    std::erase(f.keys, SDLK_ESCAPE);
    const Prompt prompt = prompts_.front();
    prompts_.erase(prompts_.begin());
    if (prompt.kind == Prompt::Notice) return;
    auto worker = worker_;
    if (choice == 1) {
        const auto prefs = prompt.kind == Prompt::Download ? "{\"download\":\"always\"}" : "{\"upload\":\"always\"}";
        wz_sync_set_prefs(prompt.account.c_str(), kGame, prefs);
    }
    if (prompt.kind == Prompt::Download) {
        if (choice == 2) { wz_sync_resolve_save(prompt.account.c_str(), kGame, prompt.save.c_str(), "keep_local", nullptr); return; }
        post([this, worker, prompt, shown = save_dir_] {
            const auto save_dir = account_save_dir(prompt.account);
            const bool took = !save_dir.empty() && take_cloud(prompt.account, prompt.save, save_dir) && save_dir == shown;
            std::lock_guard lock(worker->mutex);
            worker->done.emplace_back([this, took] { saves_changed |= took; });
        });
    } else if (choice != 2) {
        post([prompt] { wz_string_free(wz_sync_upload_blob(prompt.account.c_str(), kGame, prompt.save.c_str(), nullptr)); });
    }
}

// ---- drawing ----------------------------------------------------------------------

void Couch::draw(std::vector<std::uint8_t>& framebuffer, Screen screen, const Scene& scene, const ClientSession& session, const Lobby& lobby, const Gamepads& gamepads) {
    const int fb_w = fb_width(framebuffer);
    // In the game the UI is game.exe's screen (800x600 or 640x480, screen.hpp), centred in a wider view.
    const int ui_w = screen == Screen::InGame ? ui_width() : int(kScreenWidth), ui_h = fb_height();
    const int side = (fb_w - ui_w) / 2, hints_y = ui_h - 80;
    const auto family = gamepads.primary() ? gamepads.primary()->family : pad::Family::Xbox;
    const auto& font = scene.font;
    // Character select: whose account each seat plays.
    if (screen == Screen::CharSelect) {
        const auto all = accounts();
        const auto name_of = [&](const std::string& id) {
            for (const auto& a : all) if (a.id == id) return a.conflict ? tr("account-rename", { { "name", a.name } }) : a.name;
            return id.empty() ? tr("guest") : id;
        };
        const auto line = [&](int seat, int top) {
            const auto& colour = kSeatColours[std::size_t(std::clamp(seat, 0, 3))];
            int x = 612;
            if (typing_ && typing_->seat == seat) {
                print(framebuffer, scene, font, x, top, tr(typing_->link ? "typing-code" : "typing-name", { { "text", typing_->text + ((frames_ / 20) % 2 ? "_" : "") } }), colour);
                return;
            }
            x += draw_hint(framebuffer, scene, font, x, top - 2, "view", seat == 0 ? "key:tab" : "", "", colour, family) + 4;
            print(framebuffer, scene, font, x, top, name_of(seat_account[std::size_t(seat)]), colour);
        };
        const bool lobby_up = !lobby.seats.empty();
        if (lobby_up) print(framebuffer, scene, font, 612, 58, tr("player-seat", { { "seat", 1 } }), kSeatColours[0]);
        line(0, lobby_up ? 76 : 58);
        for (const auto& seat : lobby.seats) line(seat.seat, 118 + 62 * (seat.seat - 1) + 36);
    }
    // Online co-op's room (couch_online.hpp): always on character select, in the
    // game for 10 s after it changes (someone joined, the room closed).
    if (screen == Screen::CharSelect || screen == Screen::InGame) {
        static std::string shown;
        static std::uint64_t changed = 0;
        const auto online = online::status_line();
        if (online != shown) { shown = online; changed = frames_; d2d::log::info("online: the room's line: {}", online.empty() ? "-" : online); }
        if (!online.empty() && (screen == Screen::CharSelect || frames_ - changed < 250)) {
            const int width = text_width(font, online), left = side + (ui_w - width) / 2;
            darken(framebuffer, left - 8, 6, width + 16, 20, 60);
            print(framebuffer, scene, font, left, 9, online, kGold);
        }
    }
    // Typing outside character select (the warp menu's Players page).
    if (typing_ && screen == Screen::InGame) {
        darken(framebuffer, side + ui_w / 2 - 200, ui_h / 2 - 40, 400, 60, 80);
        print(framebuffer, scene, font, side + ui_w / 2 - 185, ui_h / 2 - 25, tr(typing_->link ? "typing-link-code" : "typing-new-account", { { "text", typing_->text + ((frames_ / 20) % 2 ? "_" : "") } }), kWhite);
    }
    // A sync question.
    if (!prompts_.empty() && screen != Screen::InGame && screen != Screen::Video) {
        const auto& prompt = prompts_.front();
        const int width = 560, left = side + (ui_w - width) / 2, top = 220;
        darken(framebuffer, left, top, width, 150, 60);
        fill(framebuffer, left, top, width, 2, kGold);
        print(framebuffer, scene, font, left + 20, top + 14, prompt.title, kGold);
        // Wrapped to the box.
        int y = top + 42;
        for (const auto& wrapped : wrap(font, prompt.text, width - 40)) { print(framebuffer, scene, font, left + 20, y, wrapped, kWhite); y += 18; }
        int x = left + 20;
        const int hints_top = top + 112;
        prompt_hits_ = {};
        int answer = 0;   // 0 yes, 1 always, 2 no: prompt_input's choice
        const auto hint = [&](std::string_view button, std::string_view key, std::string_view label) {
            const int width = draw_hint(framebuffer, scene, font, x, hints_top, button, key, label, kGold, family);
            // Clickable with a margin a finger can hit; the mouse's x has no side bars.
            prompt_hits_[std::size_t(answer++)] = { x - side - 10, hints_top - 12, width + 20, kHintHeight + 24 };
            x += width + 24;
        };
        if (prompt.kind == Prompt::Notice) hint("south", "key:enter", tr("hint-ok"));
        else if (prompt.kind == Prompt::Download) { hint("south", "key:enter", tr("hint-use-cloud")); hint("west", "key:A", tr("hint-always-newest")); hint("east", "key:esc", tr("hint-keep-this")); }
        else { hint("south", "key:enter", tr("hint-upload")); hint("west", "key:A", tr("hint-always")); hint("east", "key:esc", tr("hint-not-now")); }
    }
    // Achievements just earned (achievements()): who, and its name, at the top.
    if (screen == Screen::InGame && !menu_.open) {
        int top = 8;
        for (const auto& toast : toasts_) {
            const auto who = tr("achievement-toast", { { "seat", toast.seat + 1 } });
            const int width = std::max(text_width(font, who), text_width(font, toast.name)) + 32, left = side + (ui_w - width) / 2;
            darken(framebuffer, left, top, width, 44, 70);
            fill(framebuffer, left, top, width, 2, kGold);
            print(framebuffer, scene, font, left + 16, top + 6, who, kSeatColours[std::size_t(std::clamp(toast.seat, 0, 3))]);
            print(framebuffer, scene, font, left + 16, top + 24, toast.name, kGold);
            top += 50;
        }
    }
    if (!menu_.open || screen != Screen::InGame) return;

    // The warp menu: the game's summary, a tile per player, the bindings.
    darken(framebuffer, 0, 0, fb_w, ui_h, 90);
    const int margin = ui_w < 800 ? 20 : 60;   // the 640x480 screen keeps the tiles wide enough
    const int left = side + margin, width = ui_w - 2 * margin;
    const auto members = party_of(session);
    const auto summary = tr("menu-summary", { { "act", tr(std::format("act-{}", std::clamp(session.view_act(), 0, 4) + 1)) },
                                              { "difficulty", difficulty_word(session.hero.character.header.active_difficulty()) },
                                              { "players", int(members.size()) } });
    const auto& big = scene.font30.line_height() > 0 ? scene.font30 : font;
    print(framebuffer, scene, big, left, 60, tr(menu_.page == 1 ? "menu-players" : menu_.page == 2 ? "menu-switch-game" : menu_.page == 3 ? "menu-game-mode" : "menu-warp"), kGold);
    print(framebuffer, scene, font, left, 100, summary, kWhite);
    if (const auto* change = binding("change_mode"); change && menu_.page == 0)
        draw_hint(framebuffer, scene, font, left + text_width(font, summary) + 16, 98, change->button, change->key, change->label.empty() ? tr("menu-change-mode") : change->label, kGold, family);
    int y = 130;
    for (const int seat : lost_) { print(framebuffer, scene, font, left, y, tr("pad-lost", { { "seat", seat + 1 } }), kRed); y += 18; }

    if (menu_.page == 3) {   // Game mode: the difficulty (Diablo II's game setting), the game's own menu
        const int top = party_top_difficulty(session);
        const int current = session.hero.character.header.active_difficulty();
        y = 170;
        print(framebuffer, scene, font, left, y, tr("mode-difficulty"), kGrey);
        y += 30;
        for (int row = 0; row < 5; ++row) {
            const bool picked = row == menu_.pick;
            if (row == 3) { print(framebuffer, scene, font, left, y, tr("mode-view"), kGrey); y += 30; }
            if (picked) fill(framebuffer, left - 8, y - 2, width, 20, { 70, 55, 25 });
            std::string text = row == 4 ? tr("mode-game-menu") : row == 3 ? tr(session.split_view ? "mode-view-split" : "mode-view-shared") : difficulty_word(row);
            if (row < 3 && row == current) text = tr("mode-playing", { { "difficulty", text } });
            else if (row < 3 && row > top) text = tr("mode-locked", { { "difficulty", text } });
            print(framebuffer, scene, font, left, y, text, row < 3 && row > top ? kGrey : picked ? kGold : kWhite);
            y += row == 2 || row == 3 ? 40 : 24;
        }
        int x = left;
        x += draw_hint(framebuffer, scene, font, x, hints_y, "south", "key:enter", tr("hint-choose"), kGold, family) + 24;
        draw_hint(framebuffer, scene, font, x, hints_y, "east", "key:esc", tr("hint-back"), kGold, family);
        return;
    }
    if (menu_.page == 2) {
        const auto games = parse(menu_.switch_list_json);
        int row = 0;
        y = 170;
        if (menu_.listing) print(framebuffer, scene, font, left, y, tr("switch-looking"), kGrey);
        for (const auto& game : games.array) {
            if (game["id"].str() == kGame) continue;
            const bool picked = row == menu_.pick;
            if (picked) fill(framebuffer, left - 8, y - 2, width, 20, { 70, 55, 25 });
            print(framebuffer, scene, font, left, y, game["installed"].truthy() ? game["name"].str(game["id"].str()) : tr("switch-installs-first", { { "game", game["name"].str(game["id"].str()) } }), picked ? kGold : kWhite);
            y += 24; ++row;
        }
        if (!menu_.listing && row == 0) print(framebuffer, scene, font, left, y, tr("switch-none"), kGrey);
        int x = left;
        x += draw_hint(framebuffer, scene, font, x, hints_y, "south", "key:enter", tr("hint-warp-there"), kGold, family) + 24;
        draw_hint(framebuffer, scene, font, x, hints_y, "east", "key:esc", tr("hint-back"), kGold, family);
        return;
    }

    // A tile per seat.
    const int tile_w = (width - 3 * 12) / 4, inner = tile_w - 16;
    for (int seat = 0; seat < 4; ++seat) {
        const int x = left + seat * (tile_w + 12), top = 170;
        const auto member = std::ranges::find(members, seat, &Member::seat);
        const bool in = member != members.end();
        const auto& colour = kSeatColours[std::size_t(seat)];
        darken(framebuffer, x, top, tile_w, 200, 140);
        fill(framebuffer, x, top, tile_w, 4, in ? colour : std::array<std::uint8_t, 3>{ 70, 70, 70 });
        if (menu_.page == 1 && menu_.pick == seat) { fill(framebuffer, x, top + 196, tile_w, 4, kGold); }
        print(framebuffer, scene, font, x + 10, top + 14, tr("player-seat", { { "seat", seat + 1 } }), in ? colour : kGrey);
        if (!in) {
            draw_hint_in(framebuffer, scene, font, x + 10, top + 44, inner, "menu", "", tr("hint-to-join"), kGrey, family);
            continue;
        }
        const auto& account = seat_account[std::size_t(seat)];
        print(framebuffer, scene, font, x + 10, top + 40, account.empty() ? tr("guest") : account_name(account), kWhite);
        if (member->hero.empty()) print_in(framebuffer, scene, font, x + 10, top + 70, inner, tr("tile-choosing-hero"), kGold);
        else print(framebuffer, scene, font, x + 10, top + 70, member->hero, kGold);
        if (member->level > 0) {   // two lines when it is too wide ("Stufe 12 Totenbeschwörer")
            print_in(framebuffer, scene, font, x + 10, top + 90, inner, tr("tile-level", { { "level", member->level }, { "class", class_word(member->cls) } }), kWhite);
        }
        const int pad = last_pad_[std::size_t(seat)];
        if (pad == -2) print_in(framebuffer, scene, font, x + 10, top + 130, inner, tr("tile-controller-lost"), kRed);
        else if (pad >= 0) {
            const auto found = std::ranges::find(gamepads.pads(), SDL_JoystickID(pad), &Gamepads::Pad::id);
            draw_glyph(framebuffer, x + 10, top + 126, 22, "south", found != gamepads.pads().end() ? found->family : family);
            print(framebuffer, scene, font, x + 38, top + 130, tr("tile-playing"), kWhite);
        } else {
            draw_glyph(framebuffer, x + 10, top + 126, 22, "key:esc", family);
            print(framebuffer, scene, font, x + 50, top + 130, tr("tile-playing"), kWhite);
        }
        if (menu_.page == 1 && menu_.pick == seat) {
            const int below = top + 152 + draw_hint_in(framebuffer, scene, font, x + 10, top + 152, inner, "west", "key:A", tr("hint-account"), kGold, family);
            if (pad == -2) draw_hint_in(framebuffer, scene, font, x + 10, below + 2, inner, "north", "key:D", tr("hint-leave"), kGold, family);
        }
    }
    // The bindings, the same in every Warpzone game.
    int x = left;
    if (menu_.page == 1) {
        x += draw_hint(framebuffer, scene, font, x, hints_y, "dpad-leftright", "key:left", tr("hint-player"), kGold, family) + 24;
        draw_hint(framebuffer, scene, font, x, hints_y, "east", "key:esc", tr("hint-back"), kGold, family);
        return;
    }
    for (const auto& b : menu_bindings()) {
        if (b.action == "change_mode") continue;   // beside the summary
        x += draw_hint(framebuffer, scene, font, x, hints_y, b.button, b.key, b.label, kGold, family) + 4;
        if (b.hold) {   // held, not pressed: the ring fills while it is held
            ring(framebuffer, x + 8, hints_y + kHintHeight / 2, 8, 3, b.action == "quit_to_menu" ? menu_.hold : 0.f, kGold, { 90, 80, 60 });
            x += 16;
        }
        x += 20;
    }
}

// ---- devctl --------------------------------------------------------------------------

std::string Couch::devctl(const std::vector<std::string>& args, ClientSession& session) {
    const auto word = [&](std::size_t i) { return args.size() > i ? args[i] : std::string{}; };
    if (word(1) == "state") {
        std::string out = std::format("warp={} menu={} page={} prompts={} modal={} typing={} paused={} fetched={} lost={}", int(g_launch.warp), int(menu_.open), menu_.page,
                                      prompts_.size(), int(modal_), int(typing_.has_value()), int(session.couch_paused), int(fetched_), lost_.size());
        for (int seat = 0; seat < 4; ++seat) out += std::format(" seat{}={}", seat, seat_account[std::size_t(seat)]);
        return out + "\nok\n";
    }
    if (word(1) == "accounts") {
        std::string out;
        for (const auto& account : accounts()) out += std::format("{}\t{}\n", account.id, account.name);
        return out + "ok\n";
    }
    if (word(1) == "prompts") {
        std::string out;
        for (const auto& prompt : prompts_) out += std::format("{}\t{}\t{}\n", int(prompt.kind), prompt.save, prompt.text);
        return out + "ok\n";
    }
    if (word(1) == "hits") {   // wz hits: where the shown question's answers take a click or tap (x y w h, mouse pixels)
        std::string out;
        for (const auto& [x, y, w, h] : prompt_hits_) out += std::format("{} {} {} {}\n", x, y, w, h);
        return out + "ok\n";
    }
    if (word(1) == "sync") {   // wz sync <account>: the store's status
        return take(wz_sync_status(word(2).empty() ? nullptr : word(2).c_str(), kGame)) + "\nok\n";
    }
    if (word(1) == "lang") {   // wz lang [key]: the language shown, and a key's text in it
        std::string language(32, '\0');
        language.resize(std::min(wz_i18n_language(language.data(), language.size()), language.size()));
        return language + (word(2).empty() ? "" : "\t" + tr(word(2), { { "seat", 2 }, { "players", 3 }, { "level", 7 }, { "class", class_word(1) } })) + "\nok\n";
    }
    if (word(1) == "savedir") return std::format("{}\t{}\nok\n", g_primary, save_dir_.string());
    if (word(1) == "settings") return take(wz_accounts_settings(word(2).c_str(), kGame)) + "\nok\n";
    if (word(1) == "warpstate") return take(wz_sync_get(word(2).c_str(), kGame, "_wz.warp")) + "\nok\n";
    if (word(1) == "common") {
        const auto common = common_settings();
        return std::format("managed={} fullscreen={} master={} music={}\nok\n", int(common.managed), int(common.fullscreen), common.master_volume, common.music_volume);
    }
    return "err wz state|lang [key]|savedir|accounts|prompts|sync <account>|settings <account>|warpstate <account>|common\n";
}

}  // namespace d2d::client::wz

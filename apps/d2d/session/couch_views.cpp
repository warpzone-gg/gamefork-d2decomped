// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): the party's views (session.hpp's fork block).
// The split view: each local player their own part of the screen with their
// own camera, toggled from the warp menu's Game mode page or the F key.
// Spectators: a LAN joiner without a hero that gets one player's Views
// (docs/WARPZONE.md "Spectators"; a Warpzone room's watcher comes through
// couch/peer_bridge.hpp as such a joiner).
#include "session.hpp"

#include "load.hpp"
#include "screen.hpp"

#include <lan.hpp>
#include <log.hpp>
#include <replication.hpp>
#include <rules.hpp>
#include <sound_mix.hpp>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace d2d::client {

namespace {
auto steady_ms() -> std::uint32_t {
    return std::uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}
}  // namespace

auto ClientSession::set_split_view(bool on) -> void {
    if (split_view == on) return;
    split_view = on;
    world.split_view = on;
    d2d::log::info("couch: the {} view", on ? "split" : "shared");
    if (on || world.players.size() < 2) return;
    // Back to one screen: a party spread wider than the shared leash comes to the first player.
    auto& lead = world.lead();
    float least_x = 1e9f, most_x = -1e9f, least_y = 1e9f, most_y = -1e9f;
    for (const auto& player : world.players) {
        if (player->own_screen || !world.here(*player)) continue;
        const float screen_x = (player->player.x - player->player.y) * 80, screen_y = (player->player.x + player->player.y) * 40;
        least_x = std::min(least_x, screen_x); most_x = std::max(most_x, screen_x);
        least_y = std::min(least_y, screen_y); most_y = std::max(most_y, screen_y);
    }
    if (most_x - least_x <= World::kLeashWidth && most_y - least_y <= World::kLeashHeight) return;
    world.act_as(lead);
    world.bring_party(world.level, world.level, lead.player.x, lead.player.y, true, false);
    d2d::log::info("couch: the party gathered round {}", lead.character.name);
}

auto ClientSession::split_members() const -> std::vector<int> {
    if (!split_view || net_game || lan_client || spectating || !scene || !level || !focus_free()) return {};
    std::vector<int> ids{ hero.id };
    for (const auto& coop_player : coop) {
        if (coop_player.id <= 0 || coop_player.roster) return {};   // a seat picking its hero: its roster needs the screen
        if (std::ranges::none_of(view.others, [&](const auto& other) { return int(other.id) == coop_player.id; })) continue;
        ids.push_back(coop_player.id);
    }
    if (ids.size() < 2) return {};
    return ids;
}

// The frame: whole, or one part per player. Each part is a whole frame drawn
// round its player, the part of it that is theirs copied out; the first
// player's is drawn last, so the camera the mouse maps through is theirs.
auto ClientSession::draw(std::vector<std::uint8_t>& framebuffer, const Mouse& mouse, std::uint32_t frame_ms) -> void {
    const auto ids = split_members();
    if (ids.empty()) { split_follow = -1; draw_whole(framebuffer, mouse, frame_ms); return; }
    const int width = fb_width(framebuffer), height = fb_height();
    struct Part { int x, y, w, h; };
    std::vector<Part> parts;
    if (ids.size() == 2) parts = { { 0, 0, width / 2, height }, { width / 2, 0, width - width / 2, height } };
    else parts = { { 0, 0, width / 2, height / 2 }, { width / 2, 0, width - width / 2, height / 2 },
                   { 0, height / 2, width / 2, height - height / 2 }, { width / 2, height / 2, width - width / 2, height - height / 2 } };
    split_scratch.resize(framebuffer.size());
    Mouse away = mouse;
    away.x = away.y = -1;
    for (std::size_t turn = 0; turn < ids.size(); ++turn) {
        const std::size_t index = (turn + 1) % ids.size();          // the partners first, the first player last
        const auto& part = parts[index];
        split_follow = ids[index];
        split_dx = float(part.x + part.w / 2 - width / 2);
        split_dy = float(part.y + part.h / 2 - camera_screen_y());
        draw_whole(split_scratch, index == 0 ? mouse : away, frame_ms);
        for (int y = part.y; y < part.y + part.h; ++y) {
            const auto at = (std::size_t(y) * std::size_t(width) + std::size_t(part.x)) * 4;
            std::copy_n(split_scratch.begin() + std::ptrdiff_t(at), std::size_t(part.w) * 4, framebuffer.begin() + std::ptrdiff_t(at));
        }
    }
    split_follow = -1;
    // The seams: two pixels of dark gold.
    const auto line = [&](int x0, int y0, int x1, int y1) {
        for (int y = std::max(0, y0); y < std::min(height, y1); ++y)
            for (int x = std::max(0, x0); x < std::min(width, x1); ++x) {
                auto* pixel = &framebuffer[(std::size_t(y) * std::size_t(width) + std::size_t(x)) * 4];
                pixel[0] = 0x3c; pixel[1] = 0x2c; pixel[2] = 0x10;
            }
    };
    line(width / 2 - 1, 0, width / 2 + 1, height);
    if (ids.size() > 2) line(0, height / 2 - 1, width, height / 2 + 1);
    if (ids.size() == 3) {                                         // the fourth part: the party's middle, as the shared view has it
        const auto& part = parts[3];
        for (int y = part.y + 1; y < part.y + part.h; ++y)
            for (int x = part.x + 1; x < part.x + part.w; ++x) {
                auto* pixel = &framebuffer[(std::size_t(y) * std::size_t(width) + std::size_t(x)) * 4];
                pixel[0] /= 3; pixel[1] /= 3; pixel[2] /= 3;
            }
    }
}

// --- spectators, the host's side ------------------------------------------

auto ClientSession::lan_watch_join(int client) -> bool {
    if (lan_watchers.size() >= kMaxWatchers) { lan_host->kick(client, "no room for another spectator"); return true; }
    LanWatcher watcher{ .client = client, .follow = hero.id, .view_enc = {}, .whole_ms = steady_ms(), .events_sent = 0 };
    // Its machine draws the followed hero as its own: that hero's save, once (never written there).
    world.act_as(world.lead());
    auto bytes = world.save_bytes({});
    if (!bytes) { lan_host->kick(client, "the host couldn't describe its hero"); d2d::log::warn("lan: a spectator: {}", bytes.error()); return true; }
    (void)lan_host->send_save(client, std::span(reinterpret_cast<const std::uint8_t*>(bytes->data()), bytes->size()));
    lan_watchers.push_back(std::move(watcher));
    d2d::log::info("lan: a spectator (client {}) watches {}", client, world.lead().character.name);
    return true;
}

auto ClientSession::lan_watch_left(int client) -> void {
    if (std::erase_if(lan_watchers, [&](const LanWatcher& watcher) { return watcher.client == client; }) > 0)
        d2d::log::info("lan: spectator client {} left", client);
}

auto ClientSession::lan_watch_publish() -> void {
    if (!lan_host || !scene || lan_watchers.empty()) return;
    const auto now = steady_ms();
    for (auto& watcher : lan_watchers) {
        auto found = std::ranges::find_if(world.players, [&](const auto& seated) { return seated->id == watcher.follow; });
        if (found == world.players.end()) {                       // the followed player left: the first player's then
            watcher.follow = world.lead().id;
            watcher.view_enc.reset();
            continue;
        }
        if (!world.here(**found)) continue;
        world.act_as(**found);
        auto out = world.view();
        world.act_as(world.lead());
        for (std::size_t index = lan_cue_from; index < world.cues.due.size(); ++index) {   // this turn's that the followed player hears, as delays from now (lan_publish's rule)
            const auto& cue = world.cues.due[index];
            if (cue.sound <= 0 || std::size_t(cue.sound) >= world.game_data->sounds.size()) continue;
            const auto& row = world.game_data->sounds[std::size_t(cue.sound)];
            const auto [screen_x, screen_y2] = d2d::rules::screen_offset(cue.x - out.player.x, cue.y - out.player.y);
            if (!d2d::rules::sound_mix_pixels(std::clamp(row.volume, 0, 255), row.falloff, screen_x, screen_y2).audible) continue;
            auto heard = cue;
            heard.when_ms = cue.when_ms > world_ms ? cue.when_ms - world_ms : 0;
            out.sounds.push_back(heard);
        }
        // The followed player's events stay theirs (their own screen takes them): a copy of the new ones.
        const auto& said = (*found)->events;
        if (watcher.events_sent > said.size()) watcher.events_sent = 0;
        out.events.assign(said.begin() + std::ptrdiff_t(watcher.events_sent), said.end());
        watcher.events_sent = said.size();
        if (now - watcher.whole_ms >= kWatchWholeMs) { watcher.view_enc.reset(); watcher.whole_ms = now; }   // a whole one now and then: a stream joined late finds its feet
        const auto bytes = encode_view(*scene, out, watcher.view_enc);
        if (!lan_host->send_view(watcher.client, bytes)) watcher.view_enc.reset();
    }
}

}  // namespace d2d::client

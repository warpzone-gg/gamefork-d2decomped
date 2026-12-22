// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): online co-op through a Warpzone room (couch_online.hpp).
#include "couch_online.hpp"

#include "couch_wz.hpp"
#include <log.hpp>

#include <peer_bridge.hpp>
#include <warpzone.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <mutex>
#include <optional>
#include <set>
#include <span>
#include <string_view>
#include <thread>
#include <utility>

namespace d2d::client::online {

namespace {

// The value of the first `"key":"…"` in a libwarpzone event's JSON ("" when
// there is none, or it is not a string). Its events are flat enough for that.
std::string json_string(std::string_view json, std::string_view key) {
    const std::string needle = "\"" + std::string(key) + "\"";
    for (auto at = json.find(needle); at != std::string_view::npos; at = json.find(needle, at + 1)) {
        auto value = json.find_first_not_of(" \t\r\n", at + needle.size());
        if (value == std::string_view::npos || json[value] != ':') continue;
        value = json.find_first_not_of(" \t\r\n", value + 1);
        if (value == std::string_view::npos || json[value] != '"') continue;
        std::string out;
        for (auto i = value + 1; i < json.size() && json[i] != '"'; ++i) {
            if (json[i] == '\\' && i + 1 < json.size()) ++i;
            out.push_back(json[i]);
        }
        return out;
    }
    return {};
}

std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}

// What the screen shows, written by the room's thread.
struct Status {
    enum class State { Off, Connecting, Hosting, Waiting, Joined, Failed, Closed } state = State::Off;
    std::string code, detail;
    int players = 0;     // Host: joined peers; Join: 1 once the host is there
    int watchers = 0;    // Host: spectators connected
    bool relayed = false;
    bool friends = false;   // Host: a friends-only room (no code; only the host's friends see it)
};
std::mutex g_status_mutex;
Status g_status;

void set_status(const std::function<void(Status&)>& change) {
    std::lock_guard lock(g_status_mutex);
    change(g_status);
}

// The room's host options: the launcher's (WARPZONE_HOST_OPTIONS) with room
// for the three joiners upstream's LAN host takes.
std::string host_options() {
    std::string options = env("WARPZONE_HOST_OPTIONS");
    const auto open = options.find('{');
    if (open == std::string::npos) return R"({"max_players": 4, "spectators": "friends"})";
    if (options.find("\"max_players\"") != std::string::npos) return options;
    const auto rest = options.find_first_not_of(" \t\r\n", open + 1);
    const bool empty = rest != std::string::npos && options[rest] == '}';
    return options.insert(open + 1, empty ? "\"max_players\": 4" : "\"max_players\": 4, ");
}

struct Room {
    Mode mode;
    std::vector<std::string> args;
    std::uint16_t lan_port;
    std::string account, version;
    std::atomic<bool> stop{ false };
    std::thread thread;

    void run() {
        const auto log = [](const std::string& line) { d2d::log::info("{}", line); };
        auto fail = [](const std::string& why) {
            d2d::log::warn("online: {}", why);
            set_status([&](Status& s) { s.state = Status::State::Failed; s.detail = why; });
        };
        set_status([](Status& s) { s.state = Status::State::Connecting; });
        std::optional<couch::PeerBridge> bridge;
        if (mode == Mode::Host) bridge.emplace(couch::PeerBridge::host(lan_port, log));
        else if (auto joiner = mode == Mode::Watch ? couch::PeerBridge::spectator(lan_port, log, loopback()) : couch::PeerBridge::joiner(lan_port, log, loopback())) bridge.emplace(std::move(*joiner));
        else return fail("can't listen on " + loopback() + ":" + std::to_string(lan_port) + ": " + joiner.error());

        wz_config config{ WZ_ABI_VERSION, nullptr, wz::kGame, version.c_str(), nullptr, 0 };
        wz_client* client = account.empty() || account == "primary" ? nullptr : wz_create_as(&config, account.c_str());
        if (!client) client = wz_create(&config);
        if (!client) {
            const char* error = wz_last_error();
            return fail(std::string("no Warpzone client: ") + (error ? error : "?"));
        }
        d2d::log::info("online: {} as {}", mode == Mode::Host ? "hosting a room" : mode == Mode::Watch ? "watching a room" : "joining a room", account.empty() ? "primary" : account);
        int watchers = 0;
        bool asked = false;
        std::string host_name;
        std::optional<std::uint32_t> host_peer;
        std::set<std::uint32_t> peers;
        while (!stop) {
            wz_poll(client);
            wz_event event{};
            while (wz_next_event(client, &event)) {
                const std::string_view json = event.json ? event.json : "{}";
                switch (event.type) {
                case WZ_EVENT_LOGGED_IN:
                    if (std::exchange(asked, true)) break;
                    if (json.find("\"account\":null") != std::string_view::npos || json.find("\"account\": null") != std::string_view::npos) {
                        fail("this player has no Warpzone name yet (pick one in the launcher)");
                        break;
                    }
                    if (mode == Mode::Host) {
                        const auto options = host_options();
                        d2d::log::info("online: hosting with {}", options);
                        wz_host(client, options.c_str());
                    } else {
                        std::vector<const char*> argv;
                        for (const auto& arg : args) argv.push_back(arg.c_str());
                        if (wz_handle_launch(client, int(argv.size()), argv.data()) != 1) fail("the launch names no room to join");
                    }
                    break;
                case WZ_EVENT_ROOM_HOSTED: {
                    const auto code = json_string(json, "code");
                    d2d::log::info("online: room {} hosted, code {}", json_string(json, "id"), code.empty() ? "-" : code);
                    const bool friends = json_string(host_options(), "visibility") == "friends";
                    set_status([&](Status& s) { s.state = Status::State::Hosting; s.code = code; s.friends = friends; });
                    break;
                }
                case WZ_EVENT_ROOM_JOINED:
                    host_name = json_string(json, "host");   // the RoomInfo's host (a name); the event's own "host" is a bool
                    d2d::log::info("online: in {}'s room{}", host_name, wz_is_spectating(client) ? " as a spectator" : "");
                    // The host is in its own room too: its line stays the hosting one.
                    if (mode != Mode::Host) set_status([](Status& s) { s.state = Status::State::Waiting; });
                    break;
                case WZ_EVENT_KNOCKING:
                    set_status([](Status& s) { s.state = Status::State::Waiting; s.detail = "knocking"; });
                    break;
                case WZ_EVENT_KNOCK_DENIED:
                    fail("the host said no");
                    break;
                case WZ_EVENT_KNOCK:
                    // d2d's own LAN host refuses a full game and a wrong hardcore hero itself.
                    wz_answer_knock(client, json_string(json, "knock").c_str(), 1);
                    break;
                case WZ_EVENT_PEER_JOINED: {
                    const auto name = json_string(json, "username");
                    d2d::log::info("online: {} ({}) in the room", name, event.peer);
                    if (mode != Mode::Host && !host_peer && (host_name.empty() || name == host_name)) {
                        host_peer = event.peer;
                        bridge->set_host(event.peer);
                    }
                    if (mode == Mode::Host) peers.insert(event.peer);
                    set_status([&](Status& s) {
                        if (mode == Mode::Host) s.players = int(peers.size());
                        else if (host_peer) { s.state = Status::State::Joined; s.players = 1; s.detail = host_name; }
                    });
                    break;
                }
                case WZ_EVENT_PEER_CONNECTED:
                case WZ_EVENT_PEER_PATH: {
                    const bool relayed = json.find("\"relayed\":true") != std::string_view::npos || json.find("\"relayed\": true") != std::string_view::npos;
                    d2d::log::info("online: peer {} {}, {} ms", event.peer, relayed ? "relayed" : "direct", wz_peer_rtt_ms(client, event.peer));
                    set_status([&](Status& s) { s.relayed = relayed; });
                    break;
                }
                case WZ_EVENT_SPECTATOR_JOINED:
                    d2d::log::info("online: {} ({}) watches", json_string(json, "username"), event.peer);
                    break;
                case WZ_EVENT_SPECTATOR_CONNECTED:
                    if (mode == Mode::Host) { bridge->watch(event.peer); ++watchers; }
                    d2d::log::info("online: spectator {} connected", event.peer);
                    set_status([&](Status& s) { s.watchers = watchers; });
                    break;
                case WZ_EVENT_SPECTATOR_LEFT:
                    d2d::log::info("online: spectator {} left", event.peer);
                    bridge->peer_left(event.peer);
                    watchers = std::max(0, watchers - 1);
                    set_status([&](Status& s) { s.watchers = watchers; });
                    break;
                case WZ_EVENT_PEER_DATA:
                    if (event.channel == couch::PeerBridge::kChannel && event.reliable) bridge->received(event.peer, std::span(event.data, event.len));
                    break;
                case WZ_EVENT_PEER_LEFT:
                    d2d::log::info("online: peer {} left", event.peer);
                    bridge->peer_left(event.peer);
                    peers.erase(event.peer);
                    if (host_peer == event.peer) host_peer.reset();
                    set_status([&](Status& s) {
                        if (mode == Mode::Host) s.players = int(peers.size());
                        else { s.state = Status::State::Closed; s.players = 0; }
                    });
                    break;
                case WZ_EVENT_ROOM_CLOSED:
                case WZ_EVENT_KICKED:
                    d2d::log::info("online: the room is gone ({})", json);
                    if (host_peer) bridge->peer_left(*host_peer);
                    host_peer.reset();
                    set_status([](Status& s) { s.state = Status::State::Closed; s.players = 0; });
                    break;
                case WZ_EVENT_ERROR: {
                    const auto message = json_string(json, "message");
                    const auto op = json_string(json, "op");
                    d2d::log::warn("online: Warpzone error in {}: {}", op, message);
                    if (op == "host" || op == "join") fail(message);
                    break;
                }
                default:
                    break;
                }
            }
            bridge->pump([client](std::uint32_t peer, std::span<const std::uint8_t> bytes) {
                return wz_send(client, peer, couch::PeerBridge::kChannel, bytes.data(), bytes.size(), 1) == 1;
            });
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        bridge.reset();
        wz_destroy(client);   // closes or leaves the room (waits up to 3 s for the server)
        d2d::log::info("online: room left");
    }
};

Room* g_room = nullptr;

}  // namespace

Mode mode(int argc, char** argv) {
    Mode out = Mode::Off;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--warpzone-host") out = Mode::Host;
        if (arg == "--warpzone-join" || arg == "--warpzone-code" || arg.starts_with("--warpzone-join=") || arg.starts_with("--warpzone-code=")
            || arg.starts_with("warpzone://join/"))
            return env("WARPZONE_SPECTATE") == "1" ? Mode::Watch : Mode::Join;
    }
    if (out == Mode::Off && !env("WARPZONE_JOIN").empty()) return env("WARPZONE_SPECTATE") == "1" ? Mode::Watch : Mode::Join;
    if (out == Mode::Off && env("WARPZONE_HOST") == "1") return Mode::Host;
    return out;
}

std::string loopback() {
    const auto address = env("D2D_ONLINE_LOOPBACK");
    return address.starts_with("127.") ? address : "127.0.0.1";
}

Session::Session(Mode mode, int argc, char** argv, std::uint16_t lan_port, std::string account, std::string version) {
    if (mode == Mode::Off || g_room) return;
    g_room = new Room{ .mode = mode, .args = { argv, argv + argc }, .lan_port = lan_port, .account = std::move(account), .version = std::move(version) };
    g_room->thread = std::thread([room = g_room] { room->run(); });
}

Session::~Session() {
    if (!g_room) return;
    g_room->stop = true;
    if (g_room->thread.joinable()) g_room->thread.join();
    delete std::exchange(g_room, nullptr);
    set_status([](Status& s) { s = Status{}; });
}

std::string status_line() {
    Status s;
    {
        std::lock_guard lock(g_status_mutex);
        s = g_status;
    }
    using State = Status::State;
    switch (s.state) {
    case State::Off: return {};
    case State::Connecting: return wz::tr("online-connecting");
    case State::Hosting:
        {
            auto line = !s.code.empty() ? wz::tr("online-hosting-code", { { "code", s.code }, { "players", s.players } })
                        : s.friends    ? wz::tr("online-hosting-friends", { { "players", s.players } })
                                       : wz::tr("online-hosting", { { "players", s.players } });
            if (s.watchers > 0) line += "  " + wz::tr("online-watchers", { { "count", s.watchers } });
            return line;
        }
    case State::Waiting: return wz::tr("online-waiting");
    case State::Joined:
        if (g_room && g_room->mode == Mode::Watch) return wz::tr("online-watching", { { "host", s.detail } });
        return wz::tr(s.relayed ? "online-joined-relayed" : "online-joined", { { "host", s.detail } });
    case State::Failed: return wz::tr("online-failed", { { "reason", s.detail } });
    case State::Closed: return wz::tr("online-closed");
    }
    return {};
}

}  // namespace d2d::client::online

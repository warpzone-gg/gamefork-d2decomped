// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): online co-op through a Warpzone room
// (docs/WARPZONE.md "Online co-op"). The launcher's Host starts d2d with
// --warpzone-host: d2d hosts upstream's LAN game (as --host) and a Warpzone
// room; its Join starts d2d with --warpzone-join <room> (or a code / an
// invite): d2d plays that LAN game as --connect 127.0.0.1 would. Between them
// the room's peers carry the LAN game's byte stream (couch/peer_bridge.hpp),
// direct or relayed by the Warpzone server. The room lives on its own thread
// with its own libwarpzone client, so the game loop never waits on the network.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace d2d::client::online {

enum class Mode { Off, Host, Join, Watch };   // Watch: a Join with WARPZONE_SPECTATE=1 (the launcher's Watch)

// What the launch asks for: --warpzone-host (or WARPZONE_HOST=1) hosts;
// --warpzone-join, --warpzone-code, a warpzone://join/ link or WARPZONE_JOIN joins.
[[nodiscard]] Mode mode(int argc, char** argv);

// The loopback address a joiner's d2d connects to (D2D_ONLINE_LOOPBACK, for
// several joiners on one machine in tests; else 127.0.0.1).
[[nodiscard]] std::string loopback();

// The room's thread, from construction to destruction. `lan_port`: the
// host's own LAN game (Host), or the loopback port d2d connects to (Join).
// `account`: the playing account ("primary" or a local id, couch_wz's seat 1).
class Session {
public:
    Session(Mode mode, int argc, char** argv, std::uint16_t lan_port, std::string account, std::string version);
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
};

// One line for the screen ("" when there is no room): the room's code and
// who is in it, or what it is waiting for, in the player's language.
[[nodiscard]] std::string status_line();

}  // namespace d2d::client::online

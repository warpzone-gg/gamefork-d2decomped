// SPDX-License-Identifier: GPL-3.0-or-later
// Fork (Diablo 2 Couch): upstream's d2d LAN game (components/net/lan.hpp, a
// TCP byte stream) carried over the peers of a Warpzone room, which move
// messages of at most 1100 bytes, reliable and in order per peer. Neither
// side's d2d knows: the host's d2d listens as for --host, and the bridge
// opens one loopback connection to it per remote player; a joiner's d2d
// connects to the bridge's loopback listener as for --connect 127.0.0.1.
// Upstream's lan code stays untouched (docs/WARPZONE.md "Online co-op").
//
// A message: one op byte, then for Data up to kMaxMessage - 1 bytes of the
// stream. Open starts a new stream (a joiner's d2d connected again: the host
// drops the old one), Close ends it (either side's d2d closed it).
// Polled, no threads, no waits: the room's thread calls pump() every turn.
//
// Spectators (docs/WARPZONE.md "Spectators"): the room drops whatever a
// spectator sends, so their stream runs one way. The host's bridge opens the
// connection for them (watch()), says their hero-less Hello and answers the
// host's pings itself, and holds back Views while the spectator's messages pile
// up (the host sends a whole View now and then). A spectator's bridge sends
// nothing, keeps the host's Welcome and Save for whenever its d2d connects,
// and passes the rest on once it has.
#pragma once

#include <lan.hpp>
#include <tcp.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <expected>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace d2d::couch {

class PeerBridge {
public:
    using Peer = std::uint32_t;
    using Bytes = std::vector<std::uint8_t>;
    static constexpr std::uint8_t kChannel = 7;          // the room's channel for the stream (0-249 are the game's)
    static constexpr std::size_t kMaxMessage = 1100;     // WZ_MAX_DATAGRAM
    enum Op : std::uint8_t { Open = 1, Data = 2, Close = 3 };
    // Hands one reliable message to the room; false: not taken now, offered again next pump.
    using Send = std::function<bool(Peer, std::span<const std::uint8_t>)>;
    using Log = std::function<void(const std::string&)>;

    // The host's side: each remote player's stream becomes a connection to the
    // local d2d host on 127.0.0.1:port.
    static auto host(std::uint16_t port, Log log = {}) -> PeerBridge {
        PeerBridge bridge(log);
        bridge.host_port_ = port;
        return bridge;
    }
    // A joiner's side: listens on address:port (loopback) for the local d2d; its
    // stream goes to the room's host once set_host() names it (until then it waits).
    static auto joiner(std::uint16_t port, Log log = {}, const std::string& address = "127.0.0.1") -> std::expected<PeerBridge, std::string> {
        auto listening = net::TcpListener::listen(port, address);
        if (!listening) return std::unexpected(listening.error());
        PeerBridge bridge(log);
        bridge.listener_.emplace(std::move(*listening));
        return bridge;
    }
    // A spectator's side: a joiner that only listens.
    static auto spectator(std::uint16_t port, Log log = {}, const std::string& address = "127.0.0.1") -> std::expected<PeerBridge, std::string> {
        auto bridge = joiner(port, std::move(log), address);
        if (bridge) bridge->spectating_ = true;
        return bridge;
    }
    static constexpr std::size_t kWatchBacklog = 256;    // a spectator's messages waiting: Views are skipped beyond it

    // The host: a spectator connected; its stream to the local d2d host starts here.
    auto watch(Peer peer) -> void {
        if (!is_host()) return;
        drop(peer, "a new stream");
        auto connection = net::TcpConnection::connect("127.0.0.1", host_port_, 1000);
        if (!connection) { say("online: no local d2d host for spectator " + std::to_string(peer) + ": " + connection.error()); return; }
        const auto hello = net::lan::encode_frame(net::lan::Kind::Hello, net::lan::encode_hello({ .name = {}, .save = {} }));
        if (auto sent = connection->send(hello); !sent) { say("online: spectator " + std::to_string(peer) + ": " + sent.error()); return; }
        links_.emplace(peer, Link{ std::move(*connection), true, {} });
        say("online: spectator " + std::to_string(peer) + " watches the game");
    }

    [[nodiscard]] auto is_host() const -> bool { return !listener_; }
    // Joiner: the room's host, once joined.
    auto set_host(Peer peer) -> void { host_peer_ = peer; }

    // A message from a peer on kChannel.
    auto received(Peer peer, std::span<const std::uint8_t> message) -> void {
        if (message.empty()) return;
        const auto op = message[0];
        const auto payload = message.subspan(1);
        if (is_host()) {
            if (op == Open) {
                drop(peer, "a new stream");
                auto connection = net::TcpConnection::connect("127.0.0.1", host_port_, 1000);
                if (!connection) {
                    say("online: no local d2d host on port " + std::to_string(host_port_) + ": " + connection.error());
                    outbox_[peer].push_back(Bytes{ Close });
                    return;
                }
                links_.emplace(peer, Link{ std::move(*connection) });
                say("online: peer " + std::to_string(peer) + " connected to the game");
                return;
            }
        } else if (!host_peer_ || peer != *host_peer_) {
            return;   // only the host talks to a joiner
        }
        if (spectating_) { spectator_received(op, payload); return; }
        auto link = links_.find(key_of(peer));
        if (link == links_.end()) return;   // a stream already closed: the rest of it is dropped
        if (link->second.watcher) return;   // a spectator has nothing to say (the room drops it anyway)
        if (op == Data) {
            if (auto sent = link->second.connection.send(payload); !sent) close_link(link, "local send: " + sent.error(), false);
        } else if (op == Close) {
            close_link(link, "the other side closed", false);
        }
    }

    // The peer left the room (or the host's room closed): its stream ends.
    auto peer_left(Peer peer) -> void {
        drop(peer, "left the room");
        outbox_.erase(key_of(peer));
        if (host_peer_ && *host_peer_ == peer) host_peer_.reset();
    }

    // Accepts a joiner's d2d, moves bytes both ways, finishes closed connections.
    auto pump(const Send& send) -> void {
        if (listener_) {
            std::string from;
            if (auto accepted = listener_->accept(0, &from); accepted && *accepted) {
                // One d2d per joiner: a new connection replaces the old (a rejoin after a leave).
                drop(kJoinerKey, "replaced");
                links_.emplace(kJoinerKey, Link{ std::move(**accepted) });
                if (!spectating_) outbox_[kJoinerKey].push_back(Bytes{ Open });
                else for (const auto* kept : { &welcome_, &save_ })   // the host's Welcome and the watched hero, whenever the d2d comes
                    if (!kept->empty()) (void)links_.at(kJoinerKey).connection.send(*kept);
                say("online: the game connected");
            }
        }
        for (auto link = links_.begin(); link != links_.end();) {
            auto received = link->second.connection.receive(0);
            if (!received) {
                const auto next = std::next(link);
                close_link(link, received.error(), true);
                link = next;
                continue;
            }
            if (spectating_) { ++link; continue; }   // what a spectator's d2d says stays here
            auto& out = outbox_[link->first];
            if (link->second.watcher) {
                if (!watcher_frames(link->second, *received, out)) {
                    const auto next = std::next(link);
                    close_link(link, "the host's game sent something unreadable", true);
                    link = next;
                    continue;
                }
                ++link;
                continue;
            }
            for (std::size_t at = 0; at < received->size(); at += kMaxMessage - 1) {
                const auto take = std::min(kMaxMessage - 1, received->size() - at);
                Bytes message{ Data };
                message.insert(message.end(), received->begin() + std::ptrdiff_t(at), received->begin() + std::ptrdiff_t(at + take));
                out.push_back(std::move(message));
            }
            ++link;
        }
        if (spectating_) outbox_.clear();   // a spectator's bridge sends nothing
        for (auto& [key, queue] : outbox_) {
            const auto peer = target(key);
            if (!peer) continue;   // a joiner not in the room yet: kept
            while (!queue.empty() && send(*peer, queue.front())) queue.pop_front();
        }
        std::erase_if(closing_, [](net::TcpConnection& connection) { return connection.finish_step(); });
    }

    [[nodiscard]] auto is_spectator() const -> bool { return spectating_; }
    [[nodiscard]] auto skipped_views() const -> std::size_t { return skipped_views_; }
    // Streams open now (the host: one per joined player).
    [[nodiscard]] auto streams() const -> std::size_t { return links_.size(); }
    // Messages waiting for the room to take them.
    [[nodiscard]] auto waiting() const -> std::size_t {
        std::size_t count = 0;
        for (const auto& [key, queue] : outbox_) count += queue.size();
        return count;
    }

private:
    // A joiner keeps its one stream under this key until the host is known.
    static constexpr Peer kJoinerKey = 0xffffffffu;
    struct Link { net::TcpConnection connection; bool watcher = false; net::lan::FrameReader reader; };

    // The host's d2d to a spectator: pings answered here (and passed on), Views skipped while the room is behind.
    auto watcher_frames(Link& link, std::span<const std::uint8_t> bytes, std::deque<Bytes>& out) -> bool {
        if (bytes.empty()) return true;
        if (!link.reader.feed(bytes)) return false;
        while (auto frame = link.reader.next()) {
            if (frame->kind == net::lan::Kind::Ping) {
                if (!link.connection.send(net::lan::encode_frame(net::lan::Kind::Pong, frame->payload))) return false;
            }   // and on to the spectator: its d2d hears the host is there
            if (frame->kind == net::lan::Kind::View && out.size() > kWatchBacklog) { ++skipped_views_; continue; }
            const auto whole = net::lan::encode_frame(frame->kind, frame->payload);
            for (std::size_t at = 0; at < whole.size(); at += kMaxMessage - 1) {
                const auto take = std::min(kMaxMessage - 1, whole.size() - at);
                Bytes message{ Data };
                message.insert(message.end(), whole.begin() + std::ptrdiff_t(at), whole.begin() + std::ptrdiff_t(at + take));
                out.push_back(std::move(message));
            }
        }
        return true;
    }

    // A spectator's side: the host's stream, a frame at a time.
    auto spectator_received(std::uint8_t op, std::span<const std::uint8_t> payload) -> void {
        if (op == Close) {
            welcome_.clear(); save_.clear(); reader_ = {};
            drop(kJoinerKey, "the host closed it");
            return;
        }
        if (op != Data || !reader_.feed(payload)) return;
        while (auto frame = reader_.next()) {
            auto whole = net::lan::encode_frame(frame->kind, frame->payload);
            const auto link = links_.find(kJoinerKey);
            if (frame->kind == net::lan::Kind::Welcome) welcome_ = whole;
            else if (frame->kind == net::lan::Kind::Save) save_ = whole;
            else if (link == links_.end()) continue;              // a View nobody draws yet: the next whole one will do
            if (link == links_.end()) continue;
            if (auto sent = link->second.connection.send(whole); !sent) close_link(link, "local send: " + sent.error(), false);
        }
    }

    explicit PeerBridge(Log log) : log_(std::move(log)) {}
    auto say(const std::string& line) const -> void { if (log_) log_(line); }
    auto target(Peer key) const -> std::optional<Peer> { return key == kJoinerKey ? host_peer_ : std::optional<Peer>(key); }
    auto key_of(Peer peer) const -> Peer { return is_host() ? peer : kJoinerKey; }

    auto drop(Peer peer, const std::string& why) -> void {
        if (auto link = links_.find(key_of(peer)); link != links_.end()) close_link(link, why, false);
    }
    // Ends a stream: the local side gets what's still queued and a close; the
    // remote side a Close when it was ours that ended.
    auto close_link(std::map<Peer, Link>::iterator link, const std::string& why, bool tell) -> void {
        say("online: stream " + (link->first == kJoinerKey ? std::string("to the host") : "of peer " + std::to_string(link->first)) + " closed (" + why + ")");
        if (tell) outbox_[link->first].push_back(Bytes{ Close });
        closing_.push_back(std::move(link->second.connection));
        links_.erase(link);
    }

    Log log_;
    bool spectating_ = false;
    Bytes welcome_, save_;                    // a spectator's: the host's last Welcome and Save frames
    net::lan::FrameReader reader_;            // a spectator's: the host's stream
    std::size_t skipped_views_ = 0;
    std::uint16_t host_port_ = 0;
    std::optional<net::TcpListener> listener_;
    std::optional<Peer> host_peer_;
    std::map<Peer, Link> links_;
    std::map<Peer, std::deque<Bytes>> outbox_;
    std::vector<net::TcpConnection> closing_;
};

}  // namespace d2d::couch

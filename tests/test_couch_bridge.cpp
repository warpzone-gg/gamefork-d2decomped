// SPDX-License-Identifier: GPL-3.0-or-later
// test-links: couch net game
// Fork: the Warpzone room bridge (couch/peer_bridge.hpp). Upstream's LAN host
// and a LAN client on loopback, joined only through two bridges and a fake
// room that moves messages of at most 1100 bytes, reliable and in order:
// the hello and save arrive before the room knows the host, commands come
// in order, a View bigger than a message arrives whole, a goodbye gets its
// Save, a rejoin replaces the old stream, and a joiner leaving the room or
// the host's d2d closing shows on the other side. A second joiner, one room.
// A spectator: a one-way stream, its d2d connecting late.
#include <lan.hpp>
#include <peer_bridge.hpp>
#include <protocol.hpp>

#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <exception>
#include <random>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

using namespace d2d;
using couch::PeerBridge;
using net::lan::Bytes;

namespace {

// The room: messages queued per receiving side, in order, each checked against the limit.
struct Room {
    struct Message { PeerBridge::Peer from; Bytes bytes; };
    std::deque<Message> to_host;                 // from the joiners (each its peer id)
    std::vector<std::deque<Message>> to_joiner;  // per joiner, from the host (its peer id kHostPeer)
    std::size_t biggest = 0;
    int refuse_every = 0, offers = 0;            // a room that sometimes says "not now"
    static constexpr PeerBridge::Peer kHostPeer = 1;
    auto taker(std::deque<Message>& queue, PeerBridge::Peer from) {
        return [this, &queue, from](PeerBridge::Peer, std::span<const std::uint8_t> bytes) {
            assert(!bytes.empty() && bytes.size() <= PeerBridge::kMaxMessage);
            if (refuse_every && ++offers % refuse_every == 0) return false;
            biggest = std::max(biggest, bytes.size());
            queue.push_back({ from, Bytes(bytes.begin(), bytes.end()) });
            return true;
        };
    }
};

// Joiner n is the room's peer 10 + n.
auto joiner_peer(std::size_t n) -> PeerBridge::Peer { return PeerBridge::Peer(10 + n); }

struct Rig {
    Room room;
    net::lan::Host host;
    PeerBridge host_bridge;
    std::vector<PeerBridge> joiners;
    std::vector<net::lan::Host::Event> host_events;

    auto turn(const std::vector<net::lan::Client*>& clients, std::vector<std::vector<net::lan::Client::Event>>& client_events) -> void {
        client_events.resize(clients.size());
        for (std::size_t n = 0; n < joiners.size(); ++n) joiners[n].pump(room.taker(room.to_host, joiner_peer(n)));
        // The host's bridge sends to many peers: route by the peer it names.
        host_bridge.pump([&](PeerBridge::Peer peer, std::span<const std::uint8_t> bytes) {
            const auto n = std::size_t(peer - 10);
            assert(n < room.to_joiner.size());
            return room.taker(room.to_joiner[n], Room::kHostPeer)(peer, bytes);
        });
        while (!room.to_host.empty()) {
            const auto message = std::move(room.to_host.front());
            room.to_host.pop_front();
            host_bridge.received(message.from, message.bytes);
        }
        for (std::size_t n = 0; n < joiners.size(); ++n)
            while (!room.to_joiner[n].empty()) {
                const auto message = std::move(room.to_joiner[n].front());
                room.to_joiner[n].pop_front();
                joiners[n].received(message.from, message.bytes);
            }
        for (auto& event : host.poll()) host_events.push_back(std::move(event));
        for (std::size_t index = 0; index < clients.size(); ++index)
            if (clients[index]) for (auto& event : clients[index]->poll()) client_events[index].push_back(std::move(event));
    }
    template <class Done>
    auto until(const std::vector<net::lan::Client*>& clients, std::vector<std::vector<net::lan::Client::Event>>& events, Done done) -> bool {
        for (int round = 0; round < 800; ++round) {
            turn(clients, events);
            if (done()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(3));
        }
        return false;
    }
};

auto count(const std::vector<net::lan::Host::Event>& events, net::lan::Host::Event::Type type) -> int {
    int found = 0;
    for (const auto& event : events) found += event.type == type;
    return found;
}
auto count(const std::vector<net::lan::Client::Event>& events, net::lan::Client::Event::Type type) -> int {
    int found = 0;
    for (const auto& event : events) found += event.type == type;
    return found;
}

}  // namespace

int main() try {
    using HostType = net::lan::Host::Event::Type;
    using ClientType = net::lan::Client::Event::Type;
    const auto base = std::uint16_t(42000 + std::random_device{}() % 3000);
    const auto host_port = base, joiner_port = std::uint16_t(base + 1), second_port = std::uint16_t(base + 2);
    auto listening = net::lan::Host::listen(host_port, "127.0.0.1");
    assert(listening);
    std::vector<std::string> log;
    auto logger = [&log](const std::string& line) { log.push_back(line); };
    Rig rig{ .host = std::move(*listening), .host_bridge = PeerBridge::host(host_port, logger) };
    assert(rig.host_bridge.is_host());
    auto first = PeerBridge::joiner(joiner_port, logger);
    assert(first && !first->is_host());
    rig.joiners.push_back(std::move(*first));
    rig.room.to_joiner.resize(2);
    // A second listener on a port in use fails with a reason, not a crash.
    assert(!PeerBridge::joiner(joiner_port));

    // 1. The joiner's d2d connects before the room knows its host: its hello waits, then arrives.
    auto client = net::lan::Client::join("127.0.0.1", { .name = "Amazon", .save = Bytes(3000, 0x2a) }, joiner_port);
    assert(client);
    std::vector<std::vector<net::lan::Client::Event>> events;
    std::vector<net::lan::Client*> clients{ &*client };
    for (int round = 0; round < 50; ++round) rig.turn(clients, events);
    assert(rig.joiners[0].waiting() > 0 && rig.host_events.empty());   // the hello (3 messages) and Open held back
    rig.joiners[0].set_host(Room::kHostPeer);
    assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Joined) == 1 && count(events[0], ClientType::Welcome) == 1; }));
    for (const auto& event : rig.host_events)
        if (event.type == HostType::Joined) assert(event.hello.name == "Amazon" && event.hello.save == Bytes(3000, 0x2a));
    assert(rig.host_bridge.streams() == 1);
    const int amazon = rig.host.clients().front();

    // 2. Commands in order, none lost, through a room that sometimes says "not now".
    rig.room.refuse_every = 7;
    constexpr int kCommands = 500;
    for (int step = 0; step < kCommands; ++step) assert(client->send_command(game::encode(game::cmd::Move{ float(step), 1.0f, false })));
    assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Command) == kCommands; }));
    int expected = 0;
    for (const auto& event : rig.host_events) {
        if (event.type != HostType::Command) continue;
        const auto command = game::decode(event.command);
        assert(command && std::holds_alternative<game::cmd::Move>(*command));
        assert(std::get<game::cmd::Move>(*command).x == float(expected++));
    }
    // 3. Views far bigger than a message arrive whole and in order.
    for (int n = 0; n < 5; ++n) {
        Bytes view(40000 + std::size_t(n) * 777);
        for (std::size_t at = 0; at < view.size(); ++at) view[at] = std::uint8_t(at * 31 + std::size_t(n));
        assert(rig.host.send_view(amazon, view));
    }
    assert(rig.until(clients, events, [&] { return count(events[0], ClientType::View) == 5; }));
    int view_n = 0;
    for (const auto& event : events[0]) {
        if (event.type != ClientType::View) continue;
        assert(event.view.size() == 40000 + std::size_t(view_n) * 777);
        for (std::size_t at = 0; at < event.view.size(); at += 997) assert(event.view[at] == std::uint8_t(at * 31 + std::size_t(view_n)));
        ++view_n;
    }
    assert(rig.room.biggest == PeerBridge::kMaxMessage);
    rig.room.refuse_every = 0;

    // 4. A second joiner in the same room; both play, each its own View.
    auto second = PeerBridge::joiner(second_port, logger);
    assert(second);
    second->set_host(Room::kHostPeer);
    rig.joiners.push_back(std::move(*second));
    auto other = net::lan::Client::join("127.0.0.1", { .name = "Druid", .save = Bytes(700, 7) }, second_port);
    assert(other);
    clients.push_back(&*other);
    assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Joined) == 2 && count(events[1], ClientType::Welcome) == 1; }));
    assert(rig.host.clients().size() == 2 && rig.host_bridge.streams() == 2);

    // 5. A goodbye: the host's last Save reaches the joiner, then its d2d closes and the joiner sees Lost.
    client->leave();
    bool saved = false;
    assert(rig.until(clients, events, [&] {
        for (const auto& event : rig.host_events)
            if (event.type == HostType::Left && event.client == amazon && event.goodbye && !saved) {
                saved = true;
                assert(rig.host.send_save(amazon, Bytes(5000, 0x5a)));
                rig.host.close(amazon);
            }
        return count(events[0], ClientType::Save) == 1 && !client->connected();
    }));
    for (const auto& event : events[0]) if (event.type == ClientType::Save) assert(event.view == Bytes(5000, 0x5a));
    assert(rig.until(clients, events, [&] { return rig.host_bridge.streams() == 1; }));

    // 6. The same joiner comes back (a new connection, a new stream): the host sees a new player.
    rig.host_events.clear();
    auto again = net::lan::Client::join("127.0.0.1", { .name = "Amazon", .save = Bytes(3000, 0x2b) }, joiner_port);
    assert(again);
    clients[0] = &*again;
    events[0].clear();
    assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Joined) == 1 && count(events[0], ClientType::Welcome) == 1; }));
    assert(rig.host.clients().size() == 2);

    // 7. The second joiner drops out of the room: the host's game sees it leave.
    rig.host_events.clear();
    rig.host_bridge.peer_left(joiner_peer(1));
    clients[1] = nullptr;
    assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Left) == 1; }));
    assert(rig.host.clients().size() == 1);

    // 9. A spectator (fork): the host's bridge opens its stream and says its hero-less Hello;
    // the spectator's d2d connects later and still gets the Welcome and the Save, then Views;
    // what it sends goes nowhere, and the host's pings are answered for it.
    {
        const auto spectator_port = std::uint16_t(base + 3);
        auto watching = PeerBridge::spectator(spectator_port, logger);
        assert(watching && watching->is_spectator());
        watching->set_host(Room::kHostPeer);
        rig.joiners.push_back(std::move(*watching));
        rig.room.to_joiner.resize(3);
        clients.push_back(nullptr);
        rig.host_events.clear();
        rig.host_bridge.watch(joiner_peer(2));
        int watcher = -1;
        assert(rig.until(clients, events, [&] {
            for (const auto& event : rig.host_events)
                if (event.type == HostType::Joined && event.hello.save.empty()) watcher = event.client;
            return watcher >= 0;
        }));
        assert(rig.host.send_save(watcher, Bytes(2000, 0x33)));
        for (int n = 0; n < 3; ++n) assert(rig.host.send_view(watcher, Bytes(100, std::uint8_t(n))));   // nobody draws these yet
        for (int round = 0; round < 50; ++round) rig.turn(clients, events);
        auto viewer = net::lan::Client::join("127.0.0.1", { .name = {}, .save = {} }, spectator_port);
        assert(viewer);
        clients[2] = &*viewer;
        assert(rig.until(clients, events, [&] { return count(events[2], ClientType::Welcome) == 1 && count(events[2], ClientType::Save) == 1; }));
        assert(count(events[2], ClientType::View) == 0);                        // the old Views were dropped
        assert(rig.host.send_view(watcher, Bytes(50000, 0x44)));
        assert(rig.until(clients, events, [&] { return count(events[2], ClientType::View) == 1; }));
        for (const auto& event : events[2]) if (event.type == ClientType::Save) assert(event.view == Bytes(2000, 0x33));
        for (const auto& event : events[2]) if (event.type == ClientType::View) assert(event.view == Bytes(50000, 0x44));
        rig.host_events.clear();
        assert(viewer->send_command(game::encode(game::cmd::Move{ 1.0f, 1.0f, false })));
        // Longer than the host's timeout: the host's bridge answers its pings, nothing of the spectator's arrives.
        const auto until = std::chrono::steady_clock::now() + net::lan::kTimeout + std::chrono::milliseconds(1500);
        while (std::chrono::steady_clock::now() < until) { rig.turn(clients, events); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
        assert(count(rig.host_events, HostType::Command) == 0 && count(rig.host_events, HostType::Left) == 0);
        assert(viewer->connected());
        // The spectator leaves the room: the host's game sees it go.
        rig.host_bridge.peer_left(joiner_peer(2));
        clients[2] = nullptr;
        assert(rig.until(clients, events, [&] { return count(rig.host_events, HostType::Left) == 1; }));
    }

    // 8. The host's room goes: the joiner's game loses its host.
    rig.joiners[0].peer_left(Room::kHostPeer);
    assert(rig.until(clients, events, [&] { return !again->connected(); }));
    assert(count(events[0], ClientType::Lost) >= 1);

    std::printf("ok: bridge carried the LAN game (largest message %zu bytes, %zu log lines)\n", rig.room.biggest, log.size());
    return 0;
} catch (const std::exception& error) {
    std::fprintf(stderr, "FAIL: %s\n", error.what());
    return 1;
}

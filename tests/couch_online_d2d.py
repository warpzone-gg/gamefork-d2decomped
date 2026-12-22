#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fork (Diablo 2 Couch): online co-op through a Warpzone room (couch_online.hpp).

Usage: couch_online_d2d.py <path-to-d2d>

A local warpzone-server (WARPZONE_SERVER_BIN, built from the Warpzone release
source; never a real server) and the wz CLI (WZ_CLI, default wz on the PATH)
register three players in their own WARPZONE_HOMEs. Then, all headless:
1. The host starts with the launcher's --warpzone-host and unlisted/code
   options: d2d hosts upstream's LAN game and a room, and logs its code.
1b. A couch partner joins the host on a pad (the host's second seat).
2. Seat1 starts with --warpzone-code <code>, picks its hero on character
   select and is in the host's game through the room (direct): the host's
   World has it, its screen shows the host, the room's line is on screen.
3. The host sends Seat1 to the Blood Moor: Seat1's screen follows (Views flow);
   Seat1's own move goes through the room into the host's World.
4. Seat2 joins too, forced through the server's relay (WARPZONE_FORCE_RELAY):
   four heroes, two on the host's screen and one on each joiner's. A third
   pad on the host finds the game full and keeps choosing.
4b. A fourth player watches (WARPZONE_SPECTATE=1, the launcher's Watch): no
   hero in the host's World, the host's View on its screen, following the
   host to the Blood Moor; the room counts the spectator.
5. Seat1 quits: the host's game sees it leave, its save comes back.
6. The host quits: the room closes, Seat2's game loses its host.
7. A friends-only room (the launcher's "Friends only", kit friends): the host
   hosts again with visibility "friends", no code; its line says so. Seat2,
   not a friend, is refused by the server ("no such room") and says why on
   screen; Seat1, the host's friend, joins by the room's id (the launcher's
   "Join their game") and plays in the host's game.
Skips without the MPQs, the server binary or the CLI.
"""
import os, re, shutil, socket, struct, subprocess, sys, tempfile, time

d2d = os.path.abspath(sys.argv[1])
data = os.environ.get("D2_MPQ_DIR") or os.path.expanduser("~/Workspace/private/diablo2")
server_bin = os.environ.get("WARPZONE_SERVER_BIN", "")
wz_cli = os.environ.get("WZ_CLI", "wz")
for path, what in ((os.path.join(data, "d2data.mpq"), "MPQs"), (server_bin, "WARPZONE_SERVER_BIN"), (wz_cli, "the wz CLI")):
    if not path or not os.path.exists(path):
        print(f"SKIP: {what} not found ({path or 'unset'})")
        sys.exit(77)

top = tempfile.mkdtemp(prefix="d2d_online_")
fails, procs = [], []
shots = os.environ.get("ONLINE_SHOTS", top)

def check(what, ok, detail=""):
    print(f"  {'ok  ' if ok else 'FAIL'} {what}  {detail if not ok else ''}", flush=True)
    if not ok: fails.append(what)

def free_port(kind=socket.SOCK_STREAM):
    s = socket.socket(socket.AF_INET, kind); s.bind(("127.0.0.1", 0)); port = s.getsockname()[1]; s.close(); return port

# --- the server --------------------------------------------------------------
http, udp = free_port(), free_port(socket.SOCK_DGRAM)
srv = os.path.join(top, "server"); os.makedirs(os.path.join(srv, "data")); os.makedirs(os.path.join(srv, "games"))
shutil.copy(os.path.join(os.path.dirname(__file__), "..", "packaging", "warpzone", "diablo2-couch.toml"), os.path.join(srv, "games"))
open(os.path.join(srv, "staff.toml"), "w").write("moderators = []\nreviewers = []\nblocked_words = []\n")
open(os.path.join(srv, "server.toml"), "w").write(f'''name = "d2d-online-test"
public_url = "http://127.0.0.1:{http}"
http_listen = "127.0.0.1:{http}"
udp_listen = "127.0.0.1:{udp}"
udp_public = ["127.0.0.1:{udp}"]
data_dir = "{srv}/data"
games_dir = "{srv}/games"
staff_file = "{srv}/staff.toml"
''')
server_url = f"http://127.0.0.1:{http}"
procs.append(subprocess.Popen([server_bin, "--config", os.path.join(srv, "server.toml")], stdout=open(os.path.join(srv, "log"), "w"), stderr=subprocess.STDOUT))

def env_for(name, **extra):
    home = os.path.join(top, name)
    return dict(os.environ, HOME=home, XDG_CONFIG_HOME=home, WARPZONE_HOME=os.path.join(home, "warpzone"), WARPZONE_SERVER=server_url,
                WARPZONE_DEFAULT_SERVER=server_url, WARPZONE_OFFLINE="1", WARPZONE_FEDERATION="off", **extra)

for _ in range(100):
    try:
        socket.create_connection(("127.0.0.1", http), 0.2).close(); break
    except OSError: time.sleep(0.1)

def ctl(path, command):
    sock = socket.socket(socket.AF_UNIX); sock.settimeout(10); out = b""
    try:
        sock.connect(path); sock.sendall((command + "\n").encode())
        while not out.endswith(b"\n") or not out.rsplit(b"\n", 2)[-2].startswith((b"ok", b"err")):
            got = sock.recv(65536)
            if not got: break
            out += got
    except OSError: pass
    finally: sock.close()
    return out.decode(errors="replace")

def log_of(name, since=0): return open(os.path.join(top, name + ".log"), errors="replace").read()[since:]

def run(name, args, **extra):
    home = os.path.join(top, name); os.makedirs(os.path.join(home, "d2d"), exist_ok=True)
    open(os.path.join(home, "d2d", "d2d.cfg"), "w").write("video = 0\n")
    path = os.path.join(home, "ctl")
    if os.path.exists(path): os.remove(path)
    p = subprocess.Popen([d2d, "--data", data, "--headless", "--seed", "3", "--devctl", path, *args],
                         stdout=open(os.path.join(top, name + ".log"), "a"), stderr=subprocess.STDOUT, env=env_for(name, **extra), cwd=top)
    procs.append(p)
    for _ in range(400):
        if os.path.exists(path) and ctl(path, "ping").startswith("ok"): return p, path
        if p.poll() is not None: break
        time.sleep(0.1)
    raise SystemExit(f"FAIL: {name} didn't start:\n{log_of(name)[-3000:]}")

def wait_log(name, pattern, seconds=20, since=0):   # since: the log's length before this run (logs are appended)
    for _ in range(seconds * 10):
        found = re.search(pattern, log_of(name, since))
        if found: return found
        time.sleep(0.1)
    return None

def view(path):
    out = ctl(path, "debug view").split()
    return dict(f.split("=", 1) for f in out[1:] if "=" in f)
def parties(path): return {r[0]: int(r[1]) for r in (l.split("\t") for l in ctl(path, "debug parties").splitlines()) if len(r) == 2}
def one_party(path, names):   # upstream's LAN party (#824): couch seats and joiners in the first player's party
    p = parties(path); return set(p) == set(names) and len({p[n] for n in names}) == 1 and p[names[0]] >= 0
def levels(path): return {r[1]: int(r[7]) for r in (l.split("\t") for l in ctl(path, "debug players").splitlines()) if len(r) >= 8}
def until(test, seconds=15):
    for _ in range(seconds * 4):
        if test(): return True
        time.sleep(0.25)
    return test()

try:
    for name in ("Host", "Seat1", "Seat2", "Watcher"):
        os.makedirs(os.path.join(top, name, "warpzone"))
        out = subprocess.run([wz_cli, "register", name + "Wz"], env=env_for(name), capture_output=True, text=True, timeout=30)
        if '"username"' not in out.stdout: raise SystemExit(f"FAIL: register {name}: {out.stdout} {out.stderr}")
    # Seat1 and the host are friends (for step 7); Seat2 is not.
    out = subprocess.run([wz_cli, "friends", "add", "HostWz"], env=env_for("Seat1"), capture_output=True, text=True, timeout=30)
    asked = re.search(r'"id":\s*(\d+)', out.stdout)
    out = subprocess.run([wz_cli, "friends", "accept", asked.group(1) if asked else "?"], env=env_for("Host"), capture_output=True, text=True, timeout=30)
    if not asked or out.returncode != 0: raise SystemExit(f"FAIL: Seat1 and Host as friends: {out.stdout} {out.stderr}")
    # The joiners' heroes, made offline in their own accounts' saves.
    for home, name, cls in (("Seat1", "Seat1", 4), ("Seat2", "Seat2", 3), ("Host", "Third", 5), ("Host", "Partner", 2), ("Host", "Host", 1)):
        p, c = run(home, ["--start-screen", "ingame", "--start-class", str(cls), "--start-name", name])
        time.sleep(2); ctl(c, "quit"); p.wait(20)

    print("1. the host hosts a room")
    lan_port = free_port()
    host, H = run("Host", ["--start-screen", "charselect", "--host", str(lan_port), "--warpzone-host"],
                  WARPZONE_HOST_OPTIONS='{"visibility": "unlisted", "entry": "code", "spectators": "everyone"}')
    hosted = wait_log("Host", r"online: room (\S+) hosted, code (\S+)")
    check("the room is hosted with a code", bool(hosted) and hosted.group(2) != "-", log_of("Host")[-2000:])
    if not hosted: raise SystemExit(1)
    code = hosted.group(2)
    check("the host's room line shows the code", bool(wait_log("Host", r"online: the room's line: .*" + re.escape(code), 10)), log_of("Host")[-1500:])
    check("max_players 4 added to the launcher's options", "\"max_players\": 4, \"visibility\"" in log_of("Host"))

    # A pad in at the start makes it a co-op game (upstream's: pads are counted as a game begins).
    ctl(H, "pad 0 plug"); time.sleep(1)
    for _ in range(3):                       # the cloud upload question, one per hero: not now
        ctl(H, "key Escape"); time.sleep(0.5)
    ctl(H, "screenshot " + os.path.join(shots, "online_host_charselect.png"))
    ctl(H, "click 689 555")                  # OK: the newest hero, Host
    check("the host is in its game", until(lambda: "Host" in levels(H)), (ctl(H, "state")[:200], log_of("Host")[-1500:]))

    print("1b. the host's couch partner joins on a pad")
    def press(path, pad, button):
        ctl(path, f"pad {pad} {button} down"); time.sleep(0.15); ctl(path, f"pad {pad} {button} up"); time.sleep(0.15)
    ctl(H, "pad 1 plug"); time.sleep(0.5)
    press(H, 1, "a")                        # the seat's roster: its first hero (Partner, the newest first)
    partner = None
    if until(lambda: len(levels(H)) == 2, 10): partner = next(n for n in levels(H) if n != "Host")
    check("the host's World has its couch partner", partner in ("Partner", "Third"), (levels(H), log_of("Host")[-1500:]))
    third = "Third" if partner == "Partner" else "Partner"

    print("2. Seat1 joins by the code (direct)")
    s1, S1 = run("Seat1", ["--start-screen", "charselect", "--warpzone-code", code], D2D_ONLINE_LOOPBACK="127.0.0.2")
    check("Seat1 is in Host's room", bool(wait_log("Seat1", r"online: in HostWz's room")), log_of("Seat1")[-2000:])
    check("Seat1 sees the room's host", bool(wait_log("Seat1", r"online: HostWz \(\d+\) in the room")))
    time.sleep(1)
    ctl(S1, "screenshot " + os.path.join(shots, "online_charselect.png"))
    ctl(S1, "key Escape")                     # the cloud upload question: not now
    time.sleep(0.5)
    check("Esc answered the question and stayed on character select", "screen=charselect" in ctl(S1, "state"), ctl(S1, "state")[:200])
    ctl(S1, "click 689 555")
    check("Seat1's d2d joined the LAN game through the room", bool(wait_log("Seat1", r"lan: in 127\.0\.0\.\d's game as player \d", 30)), log_of("Seat1")[-3000:])
    check("the host's World has Seat1", until(lambda: "Seat1" in levels(H)), levels(H))
    others = lambda path: set(view(path).get("others", "-").split(","))
    check("Seat1's screen shows the host and its partner", until(lambda: {"Host", partner} <= others(S1)), view(S1))
    check("the host's peer connected (direct)", bool(wait_log("Host", r"online: peer \d+ direct")), log_of("Host")[-2000:])
    ctl(S1, "screenshot " + os.path.join(shots, "online_joined.png"))
    ctl(H, "screenshot " + os.path.join(shots, "online_host.png"))

    print("3. Views flow: the host sends Seat1 to the Blood Moor")
    ctl(H, "debug goto 2 Seat1")
    check("Seat1's screen is the Blood Moor", until(lambda: view(S1).get("level") == "2"), view(S1))
    check("the host's World has Seat1 there", levels(H).get("Seat1") == 2, levels(H))
    def spot(path, name):   # where the host's World has `name`
        for row in (l.split("\t") for l in ctl(path, "debug players").splitlines()):
            if len(row) >= 4 and row[1] == name: return (row[2], row[3])
        return None
    until(lambda: view(S1).get("near", "-") != "-", 5)   # the level's monsters reach the view a little after it
    near, before = view(S1).get("near", "-"), spot(H, "Seat1")
    # No monster in sight by the level's middle (since upstream 2e2c5094's
    # spawn changes, seed 3): a spot a few yards on instead.
    target = near.replace(",", " ") if near != "-" else (f"{float(before[0]) + 8} {float(before[1]) + 8}" if before else "")
    check("a spot to walk to", bool(target), (view(S1), before))
    ctl(S1, f"cmd move {target}")   # Seat1's own command, through the room to the host
    check("Seat1's own move reaches the host's World", until(lambda: spot(H, "Seat1") != before), (before, spot(H, "Seat1")))

    print("4. Seat2 joins through the relay")
    s2, S2 = run("Seat2", ["--start-screen", "charselect", "--warpzone-code", code], WARPZONE_FORCE_RELAY="1", D2D_ONLINE_LOOPBACK="127.0.0.3")
    check("Seat2 is in Host's room", bool(wait_log("Seat2", r"online: HostWz \(\d+\) in the room")), log_of("Seat2")[-2000:])
    time.sleep(1); ctl(S2, "key Escape"); time.sleep(0.5)
    ctl(S2, "click 689 555")
    check("Seat2's d2d joined", bool(wait_log("Seat2", r"lan: in 127\.0\.0\.\d's game as player \d", 30)), log_of("Seat2")[-3000:])
    check("Seat2's path is relayed", bool(wait_log("Seat2", r"online: peer \d+ relayed")), log_of("Seat2")[-2000:])
    four = {"Host", partner, "Seat1", "Seat2"}
    check("the host's World has four players", until(lambda: set(levels(H)) == four), levels(H))
    check("the couch seats and both joiners are one party", until(lambda: one_party(H, sorted(four)), 5), parties(H))
    check("Seat2's screen shows the host and its partner", until(lambda: {"Host", partner} <= others(S2)), view(S2))
    ctl(H, "pad 2 plug"); time.sleep(0.5)
    press(H, 2, "a"); time.sleep(1)
    check("a third pad on the host finds the game full", "the game is full" in log_of("Host") and set(levels(H)) == four, (levels(H), log_of("Host")[-1500:]))
    ctl(H, "debug goto 2 Seat2")
    check("Seat2 follows to the Blood Moor and sees Seat1", until(lambda: view(S2).get("level") == "2" and "Seat1" in view(S2).get("others", "")), view(S2))

    print("4b. a spectator watches")
    w, W = run("Watcher", ["--start-screen", "charselect", "--warpzone-code", code], WARPZONE_SPECTATE="1", D2D_ONLINE_LOOPBACK="127.0.0.4")
    check("Watcher is in Host's room as a spectator", bool(wait_log("Watcher", r"online: in HostWz's room as a spectator")), log_of("Watcher")[-2000:])
    check("the host's bridge opened the spectator's stream", bool(wait_log("Host", r"online: spectator \d+ watches the game")), log_of("Host")[-2000:])
    check("the host's game has a spectator", bool(wait_log("Host", r"lan: a spectator \(client \d+\) watches Host")), log_of("Host")[-2000:])
    check("Watcher's d2d watches Host", bool(wait_log("Watcher", r"watch: watching Host in", 40)), log_of("Watcher")[-3000:])
    check("no hero of the spectator's in the host's World", until(lambda: set(levels(H)) == four, 5), levels(H))
    check("Watcher's screen is the town with the others", until(lambda: view(W).get("level") == "1" and "Seat" not in view(W).get("others", "Seat")), view(W))
    ctl(W, "screenshot " + os.path.join(shots, "online_watcher.png"))
    ctl(H, "debug goto 2")
    check("Watcher follows the host to the Blood Moor, the joiners there", until(lambda: view(W).get("level") == "2" and "Seat1" in view(W).get("others", "")), view(W))
    check("the host still has its four players", set(levels(H)) == four, levels(H))
    ctl(W, "cmd move 10 10")                  # a spectator's command goes nowhere
    time.sleep(1)
    check("the host's game never got a spectator's command", "Watcher" not in levels(H))
    check("the room told the host of its spectator", bool(wait_log("Host", r"online: spectator \d+ connected")), log_of("Host")[-1500:])
    ctl(W, "screenshot " + os.path.join(shots, "online_watcher_moor.png"))
    ctl(W, "quit"); w.wait(30)
    check("the host saw the spectator go", bool(wait_log("Host", r"(lan: spectator client \d+ left|online: spectator \d+ left)", 20)), log_of("Host")[-1500:])

    print("5. Seat1 quits: the host's game sees it go")
    ctl(S1, "quit")
    s1.wait(30)
    check("the host's World lost Seat1", until(lambda: "Seat1" not in levels(H)), levels(H))
    press(H, 2, "a")                        # the waiting pad's player gets the free place
    check("the waiting couch seat joins in Seat1's place", until(lambda: set(levels(H)) == {"Host", partner, third, "Seat2"}, 10), levels(H))
    check("the late couch seat is in the party too", until(lambda: one_party(H, ["Host", partner, third, "Seat2"]), 5), parties(H))
    check("Seat1 got its save back before leaving", "lan: the host's save of Seat1: written" in log_of("Seat1"), log_of("Seat1")[-1500:])
    check("the host saw Seat1 leave", bool(wait_log("Host", r"lan: player \d+ left")), log_of("Host")[-1500:])
    check("Seat1's room was left", "online: room left" in log_of("Seat1"))

    print("6. the host quits: Seat2's game loses its host")
    ctl(H, "quit")
    host.wait(30)
    check("the host closed its room", "online: room left" in log_of("Host"))
    check("Seat2 noticed the room or the host going", bool(wait_log("Seat2", r"online: (the room is gone|peer \d+ left)", 30)), log_of("Seat2")[-2000:])
    check("Seat2's game is out of the host's game", bool(wait_log("Seat2", r"lan: (out of the host's game|.*leaving the game)", 20)), log_of("Seat2")[-1500:])
    ctl(S2, "quit")
    s2.wait(30)

    print("7. a friends-only room: the host's friend gets in, a stranger does not")
    mark = {name: len(log_of(name)) for name in ("Host", "Seat1", "Seat2")}
    lan_port = free_port()
    host, H = run("Host", ["--start-screen", "charselect", "--host", str(lan_port), "--warpzone-host"],
                  WARPZONE_HOST_OPTIONS='{"visibility": "friends", "entry": "open", "spectators": "friends"}')
    hosted = wait_log("Host", r"online: room (\S+) hosted, code (\S+)", since=mark["Host"])
    check("the friends-only room is hosted, without a code", bool(hosted) and hosted.group(2) == "-", log_of("Host", mark["Host"])[-2000:])
    if not hosted: raise SystemExit(1)
    room = hosted.group(1)
    check("the host's line says it is for friends", bool(wait_log("Host", r"online: the room's line: Online room for friends: 0 joined", 10, mark["Host"])), log_of("Host", mark["Host"])[-1500:])
    for _ in range(5):                       # questions left from before (cloud uploads): not now
        if ctl(H, "wz prompts").strip() == "ok": break
        ctl(H, "key Escape"); time.sleep(0.5)
    ctl(H, "click 689 555")                  # OK: the newest hero, Host
    check("the host is in its game again", until(lambda: "Host" in levels(H)), (ctl(H, "state")[:200], log_of("Host", mark["Host"])[-1500:]))
    ctl(H, "screenshot " + os.path.join(shots, "online_friends_host.png"))
    s2, S2 = run("Seat2", ["--start-screen", "charselect", "--warpzone-join", room], D2D_ONLINE_LOOPBACK="127.0.0.3")
    refused = wait_log("Seat2", r"online: Warpzone error in join: (.*)", 20, mark["Seat2"])
    check("Seat2 (no friend) is refused", bool(refused) and "Seat2" not in levels(H), log_of("Seat2", mark["Seat2"])[-2000:])
    check("Seat2's screen says why", bool(wait_log("Seat2", r"online: the room's line: Online play failed", 10, mark["Seat2"])), log_of("Seat2", mark["Seat2"])[-1500:])
    check("Seat2 was not in the host's room", not re.search(r"online: in HostWz's room", log_of("Seat2", mark["Seat2"])))
    ctl(S2, "quit"); s2.wait(30)
    s1, S1 = run("Seat1", ["--start-screen", "charselect", "--warpzone-join", room], D2D_ONLINE_LOOPBACK="127.0.0.2")
    check("Seat1 (a friend) is in Host's friends-only room", bool(wait_log("Seat1", r"online: in HostWz's room", 20, mark["Seat1"])), log_of("Seat1", mark["Seat1"])[-2000:])
    check("Seat1 sees the room's host", bool(wait_log("Seat1", r"online: HostWz \(\d+\) in the room", 20, mark["Seat1"])))
    time.sleep(1)
    for _ in range(5):
        if ctl(S1, "wz prompts").strip() == "ok": break
        ctl(S1, "key Escape"); time.sleep(0.5)
    ctl(S1, "click 689 555")
    check("Seat1's d2d joined the friends-only game", bool(wait_log("Seat1", r"lan: in 127\.0\.0\.\d's game as player \d", 30, mark["Seat1"])), log_of("Seat1", mark["Seat1"])[-3000:])
    check("the host's World has Seat1", until(lambda: "Seat1" in levels(H)), levels(H))
    check("the host's line counts its friend", bool(wait_log("Host", r"online: the room's line: Online room for friends: 1 joined", 10, mark["Host"])), log_of("Host", mark["Host"])[-1500:])
    ctl(S1, "screenshot " + os.path.join(shots, "online_friends_joined.png"))
    ctl(S1, "quit"); s1.wait(30)
    ctl(H, "quit"); host.wait(30)
finally:
    for p in procs:
        if p.poll() is None:
            p.kill(); p.wait()
    if fails:
        print(f"logs in {top}")
    elif "ONLINE_SHOTS" not in os.environ:
        shutil.rmtree(top, ignore_errors=True)

print("FAIL:" if fails else "ok: online co-op through a Warpzone room", ", ".join(fails))
sys.exit(1 if fails else 0)

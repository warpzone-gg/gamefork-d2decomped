#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fork (Diablo 2 Couch): the Warpzone baseline (docs/WARPZONE.md).

Usage: warpzone_d2d.py <path-to-d2d>

Offline (WARPZONE_SERVER is a closed local port, so nothing reaches a real
server), in its own WARPZONE_HOME:
1. The launcher's common settings apply (WARPZONE_SETTINGS).
2. Character select with two virtual pads: each seat has its own Warpzone
   account; the second pad's View steps to "new account", a name is typed
   and that account is the seat's. The partner picks Beta, player 1 starts.
3. In the game, a pad unplugged pauses on the warp menu; back in, the game resumes.
   Player 1's Act I boss quest done with two heroes in the game earns that
   account Act I and the group achievement; Robin's (Beta's quest open) nothing.
4. Quitting puts each hero into its own player's cloud saves (queued
   offline) and writes the party's warp state.
5. A warp start (--warpzone-warp): offline no upload question waits, the
   same party is back in the game without a menu; START opens the warp
   menu (the world paused), RB its Players page, Y its Game mode page (A on
   the difficulty played resumes), a tap on Q does nothing, B held quits to character
   select, where both heroes ask to be uploaded; a tap answers the first.
6. Save data per account: the old shared save/ folder and d2d.cfg's options
   went to the first account; Tab gives player 1 Robin, whose own folder
   holds only Beta (kept from the co-op game); a game as Robin writes Beta
   and its options there, not into the first account's; the next start is
   Robin's, and Tab back shows the first account's three heroes again.
7. The first warp: no last hero picks the newest hero; Y's Game mode page
   restarts the game on Nightmare; with no hero at all a new one is made and
   the warp goes straight into the game (keyboard Q held 0.8 s quits).
Skips without the MPQs.
"""
import atexit, json, os, platform, socket, struct, subprocess, sys, tempfile, time

d2d = sys.argv[1]
data = os.environ.get("D2_MPQ_DIR") or os.path.expanduser("~/Workspace/private/diablo2")
if not os.path.exists(os.path.join(data, "d2data.mpq")):
    print(f"SKIP: {data}/d2data.mpq not found")
    sys.exit(77)

home = tempfile.mkdtemp(prefix="d2d_wz_")
user = os.path.join(home, "Library/Preferences/d2d" if platform.system() == "Darwin" else ".config/d2d")
saves = os.path.join(user, "save")
os.makedirs(saves)
def write_hero(folder, name, cls, played, progression=0):
    b = bytearray(0x2FD)
    struct.pack_into("<III", b, 0, 0xAA55AA55, 96, len(b))
    b[0x14:0x14 + len(name)] = name.encode()
    b[0x24], b[0x25], b[0x28], b[0x2B] = 0x20, progression, cls, 10
    struct.pack_into("<I", b, 0x30, played)
    path = os.path.join(folder, name + ".d2s")
    with open(path, "wb") as f:
        f.write(b)
    # Character select lists the newest file first (FUN_00438ad0): each hero
    # written is a minute older than the last, so they list as written.
    write_hero.made = getattr(write_hero, "made", 0) + 1
    os.utime(path, (time.time() - 86400 - write_hero.made * 60,) * 2)
for index, name in enumerate(["Alpha", "Beta", "Gamma"]):
    write_hero(saves, name, index + 1, 1_000_000 - index)
patch = os.environ.get("D2_PATCH_INSTALLER")
def write_cfg(folder, extra=""):
    with open(os.path.join(folder, "d2d.cfg"), "w") as f:
        f.write(extra)
        if patch and os.path.exists(patch):
            f.write(f"patch = {patch}\n")
write_cfg(user, "automap_mode = 1\n")                             # an option: the first account's after the move
def make_env(top):
    wz = os.path.join(top, "warpzone")
    os.makedirs(wz)
    path = os.path.join(wz, "settings.json")
    with open(path, "w") as f:
        json.dump({"display": "windowed", "volume": {"master": 0.5, "music": 1.0, "effects": 1.0}}, f)
    return wz, path, dict(os.environ, HOME=top, WARPZONE_HOME=wz, WARPZONE_SETTINGS=path,
                          WARPZONE_SERVER="http://127.0.0.1:9", WARPZONE_DEFAULT_SERVER="http://127.0.0.1:9", WARPZONE_FEDERATION="off")
wz_home, settings, env = make_env(home)
shots = os.environ.get("WZ_SHOTS", home)

sock_path = os.path.join(tempfile.gettempdir(), f"d2d_wz_{os.getpid()}.sock")
proc = None

def start(*extra):
    global proc
    if os.path.exists(sock_path):
        os.remove(sock_path)
    proc = subprocess.Popen([d2d, "--headless", "--seed", "3", "--data", data, "--devctl", sock_path, *extra], env=env)
    atexit.register(lambda p=proc: p.poll() is None and p.kill())
    for _ in range(400):
        if os.path.exists(sock_path):
            break
        assert proc.poll() is None, "d2d exited during startup"
        time.sleep(0.1)
    frames(1)

def cmd(line):
    with socket.socket(socket.AF_UNIX) as s:
        s.settimeout(20)
        s.connect(sock_path)
        s.sendall((line + "\n").encode())
        out = ""
        while not out.endswith("\n") or not out.rsplit("\n", 2)[-2].startswith(("ok", "err")):
            chunk = s.recv(65536)
            assert chunk, f"{line!r}: connection closed after {out!r}"
            out += chunk.decode()
    assert not out.rsplit("\n", 2)[-2].startswith("err"), f"{line!r} -> {out!r}"
    return out

def frames(n):
    frame = lambda: int(cmd("info").split("frame=")[1].split()[0])
    want, deadline = frame() + n, time.time() + 20 + n / 10
    while frame() < want:
        assert time.time() < deadline, f"stuck waiting for frame {want}"
        time.sleep(0.005)

def wz():
    line = cmd("wz state").splitlines()[0]
    return dict(item.split("=", 1) for item in line.split())

def wait(what, check, seconds=20):
    deadline = time.time() + seconds
    while not check():
        assert time.time() < deadline, f"timed out: {what} ({wz()}, {cmd('state').strip()})"
        frames(2)

def earned(account):
    """The achievement ids in an account's journal on this machine (libwarpzone's)."""
    path = os.path.join(wz_home, "accounts", account, "achievements", "diablo2-couch", "journal.json")
    if not os.path.exists(path):
        return set()
    with open(path) as f:
        return set(json.load(f).get("unlocked", {}))

def players():
    rows = [line.split("\t") for line in cmd("debug players").splitlines() if "\t" in line]
    return {row[1] for row in rows}

def press(pad, button, hold=3):
    cmd(f"pad {pad} {button} down"); frames(hold)
    cmd(f"pad {pad} {button} up"); frames(3)

def stop():
    try:
        cmd("quit")
    except (OSError, AssertionError):
        pass
    proc.wait(timeout=30)

# ---- 1. common settings, 2. accounts per seat --------------------------------------
start("--start-screen", "charselect")
common = cmd("wz common")
assert "managed=1 fullscreen=0 master=25 music=100" in common, common   # perceptual 0.5 -> gain 0.25
cmd("pad 0 plug")
cmd("pad 1 plug")
frames(40)
state = wz()
assert state["seat0"] == "primary" and state["seat1"] == "", state   # one account here: player 2 is a guest
press(1, "back")                                                    # View: past the accounts (player 1's) to "new account"
wait("typing a new account", lambda: wz()["typing"] == "1")
cmd("text Robin")
frames(3)
cmd("key Return")
wait("the typed account", lambda: wz()["typing"] == "0")
robin = wz()["seat1"]
names = dict(line.split("\t") for line in cmd("wz accounts").splitlines() if "\t" in line)
assert names.get(robin) == "Robin", (robin, names)
press(1, "a")                                                       # the roster; A on Beta (Alpha is player 1's)
press(1, "a")
frames(5)
cmd("screenshot " + os.path.join(shots, "wz_lobby.png"))
cmd("key Return")                                                   # player 1 starts as Alpha
wait("in the game", lambda: "screen=ingame" in cmd("state"))
frames(40)
assert players() == {"Alpha", "Beta"}, players()
wait("Beta is Robin's hero", lambda: json.loads(cmd("wz settings " + robin).splitlines()[0] or "null") and
     json.loads(cmd("wz settings " + robin).splitlines()[0]).get("hero") == "Beta", 10)

# ---- 3. a lost controller pauses ------------------------------------------------------
assert wz()["menu"] == "0"
cmd("pad 1 unplug")
wait("paused on the warp menu", lambda: wz()["menu"] == "1" and wz()["paused"] == "1" and wz()["lost"] == "1")
cmd("screenshot " + os.path.join(shots, "wz_lost.png"))
cmd("pad 1 plug")
wait("the pad back", lambda: wz()["lost"] == "0")
wait("resumed", lambda: wz()["menu"] == "0" and wz()["paused"] == "0")
assert players() == {"Alpha", "Beta"}, players()

# ---- 3b. kit achievements: a boss down in company -------------------------------------
assert earned("primary") == set() and earned(robin) == set(), (earned("primary"), earned(robin))
cmd("debug quest 6")                                                # Alpha's Act I boss quest done (Beta's not)
wait("Alpha's achievements", lambda: {"act1-normal", "side-by-side"} <= earned("primary"), 10)
frames(4)
cmd("screenshot " + os.path.join(shots, "wz_achievement.png"))
frames(40)
assert earned("primary") == {"act1-normal", "side-by-side"}, earned("primary")
assert earned(robin) == set(), earned(robin)                        # Beta's quest not done: Robin earns nothing

# ---- 4. quit: the heroes into their players' saves -------------------------------------
stop()
start("--start-screen", "title")
alpha = json.loads(cmd("wz sync primary").splitlines()[0])
beta = json.loads(cmd("wz sync " + robin).splitlines()[0])
assert [s["name"] for s in alpha["saves"]] == ["Alpha.d2s"], alpha
assert [s["name"] for s in beta["saves"]] == ["Beta.d2s"], beta
warp_state = json.loads(cmd("wz warpstate primary").splitlines()[0])
party = next(iter(warp_state.values()))
assert party["save"] == ["Alpha", "Beta"] and party["accounts"] == ["primary", robin], warp_state
stop()

# ---- 5. warp: straight back in, the warp menu ------------------------------------------
start("--warpzone-warp")
cmd("pad 0 plug")
cmd("pad 1 plug")
# Offline (the test's server is a closed port) no upload question holds the warp up.
wait("warped into the game", lambda: "screen=ingame" in cmd("state"), 30)
frames(40)
assert players() == {"Alpha", "Beta"}, players()
press(0, "start")
wait("the warp menu", lambda: wz()["menu"] == "1" and wz()["paused"] == "1")
cmd("screenshot " + os.path.join(shots, "wz_menu.png"))
press(0, "rightshoulder")
wait("its Players page", lambda: wz()["page"] == "1")
cmd("screenshot " + os.path.join(shots, "wz_players.png"))
press(0, "b")
wait("back", lambda: wz()["page"] == "0")
press(0, "y")                                                       # Y: the Game mode page
wait("the Game mode page", lambda: wz()["page"] == "3")
cmd("screenshot " + os.path.join(shots, "wz_mode.png"))
press(0, "a")                                                       # A on Normal, the difficulty played: resume
wait("resumed from the mode page", lambda: wz()["menu"] == "0" and "difficulty=0" in cmd("state"))
press(0, "start")
wait("the warp menu again", lambda: wz()["menu"] == "1")
cmd("key Q")                                                        # a tap on Q: nothing (quitting is held)
frames(30)
assert wz()["menu"] == "1" and "screen=ingame" in cmd("state"), "a tap on Q quit"
cmd("key Q down")                                                   # held a while: the ring fills, the game stays
time.sleep(0.4)
frames(2)
cmd("screenshot " + os.path.join(shots, "wz_hold.png"))
cmd("key Q up")
frames(30)
assert wz()["menu"] == "1" and "screen=ingame" in cmd("state"), "Q let go early quit"
press(0, "b", hold=70)                                              # held: quit to character select
wait("character select", lambda: "screen=charselect" in cmd("state"), 20)
# Leaving the game kept both heroes for their accounts: each asks to go up.
wait("the upload questions", lambda: int(wz()["prompts"]) >= 2, 10)
cmd("screenshot " + os.path.join(shots, "wz_upload.png"))
# A tap on "Not now" answers the first (touch has no keys; outside the game
# Android hands a tap over as SDL's mouse click); its release is the
# question's, not character select's below.
frames(2)
x, y, w, h = map(int, cmd("wz hits").splitlines()[2].split())
assert w > 0, cmd("wz hits")
asked = int(wz()["prompts"])
cmd(f"click {x + w // 2} {y + h // 2}"); frames(4)
assert int(wz()["prompts"]) == asked - 1, "a tap on Not now did not answer the question"
assert "screen=charselect" in cmd("state"), "the tap went on to character select"
while int(wz()["prompts"]) > 0:
    press(0, "b")                                                   # Not now
stop()

# ---- 6. save data per account ----------------------------------------------------------
def savedir():
    account, folder = cmd("wz savedir").splitlines()[0].split("\t")
    return account, folder

def heroes(folder):
    return sorted(f for f in os.listdir(folder) if f.endswith(".d2s"))

def screen_state():
    return dict(item.split("=", 1) for item in cmd("state").split() if "=" in item)

start("--start-screen", "charselect")
wait("fetched", lambda: wz()["fetched"] == "1")
account, primary_dir = savedir()
assert account == "primary" and os.path.realpath(primary_dir) != os.path.realpath(saves), (account, primary_dir)
assert heroes(primary_dir) == ["Alpha.d2s", "Beta.d2s", "Gamma.d2s"], heroes(primary_dir)
with open(os.path.join(primary_dir, "options.cfg")) as f:
    assert "automap_mode = 1" in f.read()
assert screen_state()["saves"] == "3", screen_state()
cmd("key Tab")                                                      # player 1: the next account, Robin
wait("Robin's folder", lambda: savedir()[0] == robin and screen_state()["saves"] == "1")
robin_dir = savedir()[1]
assert heroes(robin_dir) == ["Beta.d2s"] and screen_state()["name"] == "Beta", (heroes(robin_dir), screen_state())
assert not os.path.exists(os.path.join(robin_dir, "options.cfg"))
cmd("screenshot " + os.path.join(shots, "wz_robin.png"))
with open(os.path.join(primary_dir, "Beta.d2s"), "rb") as f:
    primary_beta = f.read()
robin_beta_at = os.stat(os.path.join(robin_dir, "Beta.d2s")).st_mtime_ns
cmd("key Return")                                                   # Robin plays Beta
wait("in the game", lambda: "screen=ingame" in cmd("state"))
frames(40)
for _ in range(8):                                                  # Save and Exit Game
    if "screen=charselect" in cmd("state"):
        break
    if not screen_state()["gamemenu"].startswith("0:"):
        cmd("key Up"); frames(2); cmd("key Return"); frames(6)
    else:
        cmd("key Escape"); frames(6)
wait("character select", lambda: "screen=charselect" in cmd("state"))
assert os.stat(os.path.join(robin_dir, "Beta.d2s")).st_mtime_ns > robin_beta_at, "Beta not saved into Robin's folder"
with open(os.path.join(primary_dir, "Beta.d2s"), "rb") as f:
    assert f.read() == primary_beta, "the first account's Beta changed"
with open(os.path.join(robin_dir, "options.cfg")) as f:
    robin_options = f.read()
assert "mini_panel" in robin_options and "automap_mode" not in robin_options, robin_options
with open(os.path.join(user, "d2d.cfg")) as f:
    assert "mini_panel" not in f.read(), "an option went into the machine's d2d.cfg"
stop()
start("--start-screen", "charselect")                               # the current player is Robin now
wait("Robin's folder again", lambda: savedir()[0] == robin and screen_state()["saves"] == "1" and wz()["seat0"] == robin)
for _ in range(3):                                                  # back round: new account, link code, the first account
    cmd("key Tab"); frames(3)
wait("the first account's folder", lambda: savedir()[0] == "primary" and screen_state()["saves"] == "3")
stop()
# ---- 7. the first warp: the newest hero, the Game mode page, a new hero --------------
first = tempfile.mkdtemp(prefix="d2d_wz_first_")
first_user = os.path.join(first, "Library/Preferences/d2d" if platform.system() == "Darwin" else ".config/d2d")
os.makedirs(os.path.join(first_user, "save"))
write_hero(os.path.join(first_user, "save"), "Delta", 1, 900_000, progression=5)   # Normal beaten: Nightmare open
write_hero(os.path.join(first_user, "save"), "Epsilon", 2, 800_000)
write_cfg(first_user)
_, _, env = make_env(first)
start("--warpzone-warp")
wait("warped in as the newest hero", lambda: "screen=ingame" in cmd("state"), 30)
assert screen_state()["name"] == "Delta" and screen_state()["difficulty"] == "0", screen_state()
frames(20)
cmd("key Escape")
wait("the warp menu", lambda: wz()["menu"] == "1")
cmd("key M")                                                        # M: the Game mode page
wait("the Game mode page", lambda: wz()["page"] == "3")
cmd("key Down"); frames(2)
cmd("key Return")                                                   # Nightmare: saved, and straight back in on it
wait("back in on Nightmare", lambda: "screen=ingame" in cmd("state") and screen_state()["difficulty"] == "1", 40)
assert screen_state()["name"] == "Delta", screen_state()
frames(20)
cmd("key Escape")
wait("the warp menu", lambda: wz()["menu"] == "1")
cmd("key Escape")                                                   # Esc resumes; the game's own menu stays shut
wait("resumed", lambda: wz()["menu"] == "0")
frames(10)
assert screen_state()["gamemenu"].startswith("0:"), screen_state()["gamemenu"]
cmd("key Escape")
wait("the warp menu", lambda: wz()["menu"] == "1")
cmd("key Q down")                                                   # Q held 0.8 s: character select
wait("character select", lambda: "screen=charselect" in cmd("state"), 20)
cmd("key Q up")
stop()

empty = tempfile.mkdtemp(prefix="d2d_wz_empty_")
empty_user = os.path.join(empty, "Library/Preferences/d2d" if platform.system() == "Darwin" else ".config/d2d")
os.makedirs(empty_user)
write_cfg(empty_user)
_, _, env = make_env(empty)
start("--warpzone-warp")
wait("warped in with a new hero", lambda: "screen=ingame" in cmd("state"), 40)
hero = screen_state()["name"]
_, folder = savedir()
assert heroes(folder) == [hero + ".d2s"], (hero, heroes(folder))
stop()
print("OK: Warpzone baseline: settings, accounts per seat, lost-pad pause, cloud saves, warp start and menu, save data per account, first warp")

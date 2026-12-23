#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fork (Diablo 2 Couch): our own text follows the launcher's language.

Usage: couch_i18n_d2d.py <path-to-d2d> [640x480]

For each of en, de, fr, es, zh-Hans and ru as the launcher's language
(WARPZONE_SETTINGS "language"), offline in its own WARPZONE_HOME: d2d shows
that language, the co-op lobby with a second pad joined, then in the game the
warp menu and its Game mode page, each screenshotted (WZ_SHOTS, else a temp
dir); the drawn text must differ between languages (it is drawn, not empty).
"auto" with LANG=de_DE.UTF-8 (the system's) is German too. With 640x480, the same in
game.exe's smaller in-game screen (`resolution = 0`), where the player tiles are narrowest.
Skips without the MPQs.
"""
import atexit, hashlib, json, os, platform, socket, struct, subprocess, sys, tempfile, time

d2d = sys.argv[1]
data = os.environ.get("D2_MPQ_DIR") or os.path.expanduser("~/Workspace/private/diablo2")
if not os.path.exists(os.path.join(data, "d2data.mpq")):
    print(f"SKIP: {data}/d2data.mpq not found")
    sys.exit(77)
shots = os.environ.get("WZ_SHOTS") or tempfile.mkdtemp(prefix="d2d_i18n_shots_")
os.makedirs(shots, exist_ok=True)
patch = os.environ.get("D2_PATCH_INSTALLER")
small = sys.argv[2:] == ["640x480"]
proc, sock_path = None, os.path.join(tempfile.gettempdir(), f"d2d_i18n_{os.getpid()}.sock")

EXPECT = {   # the warp menu's Players title, and player-seat for seat 2
    "en": ("Players", "Player 2"), "de": ("Spieler", "Spieler 2"), "fr": ("Joueurs", "Joueur 2"),
    "es": ("Jugadores", "Jugador 2"), "zh-Hans": ("玩家", "玩家 2"), "ru": ("Игроки", "Игрок 2"),
}

def cmd(line):
    with socket.socket(socket.AF_UNIX) as s:
        s.settimeout(20)
        s.connect(sock_path)
        s.sendall((line + "\n").encode())
        out = b""
        while not out.endswith(b"\n") or not out.rsplit(b"\n", 2)[-2].startswith((b"ok", b"err")):
            chunk = s.recv(65536)
            assert chunk, f"{line!r}: connection closed after {out!r}"
            out += chunk
    text = out.decode()
    assert not text.rsplit("\n", 2)[-2].startswith("err"), f"{line!r} -> {text!r}"
    return text

def frames(n):
    frame = lambda: int(cmd("info").split("frame=")[1].split()[0])
    want, deadline = frame() + n, time.time() + 20 + n / 10
    while frame() < want:
        assert time.time() < deadline, f"stuck waiting for frame {want}"
        time.sleep(0.005)

def wz():
    return dict(item.split("=", 1) for item in cmd("wz state").splitlines()[0].split())

def wait(what, check, seconds=20):
    deadline = time.time() + seconds
    while not check():
        assert time.time() < deadline, f"timed out: {what} ({wz()}, {cmd('state').strip()})"
        frames(2)

def press(pad, button, hold=3):
    cmd(f"pad {pad} {button} down"); frames(hold)
    cmd(f"pad {pad} {button} up"); frames(3)

def write_hero(folder, name, cls):
    b = bytearray(0x2FD)
    struct.pack_into("<III", b, 0, 0xAA55AA55, 96, len(b))
    b[0x14:0x14 + len(name)] = name.encode()
    b[0x24], b[0x28], b[0x2B] = 0x20, cls, 10
    with open(os.path.join(folder, name + ".d2s"), "wb") as f:
        f.write(b)

def run(lang, system_lang=None):
    global proc
    home = tempfile.mkdtemp(prefix="d2d_i18n_")
    user = os.path.join(home, "Library/Preferences/d2d" if platform.system() == "Darwin" else ".config/d2d")
    os.makedirs(os.path.join(user, "save"))
    for name, cls in (("Alpha", 1), ("Beta", 2)):
        write_hero(os.path.join(user, "save"), name, cls)
    with open(os.path.join(user, "d2d.cfg"), "w") as f:
        f.write(f"patch = {patch}\n" if patch and os.path.exists(patch) else "")
        if small: f.write("resolution = 0\n")
    wz_home = os.path.join(home, "warpzone")
    os.makedirs(wz_home)
    settings = os.path.join(wz_home, "settings.json")
    with open(settings, "w") as f:
        json.dump({"display": "windowed", "language": lang}, f)
    env = dict(os.environ, HOME=home, WARPZONE_HOME=wz_home, WARPZONE_SETTINGS=settings,
               WARPZONE_SERVER="http://127.0.0.1:9", WARPZONE_DEFAULT_SERVER="http://127.0.0.1:9", WARPZONE_FEDERATION="off")
    for key in ("LANGUAGE", "LC_ALL", "LC_MESSAGES"):
        env.pop(key, None)
    env["LANG"] = system_lang or "C.UTF-8"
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
    def stop():
        try:
            cmd("quit")
        except (OSError, AssertionError):
            pass
        proc.wait(timeout=30)
    def shot(name):
        frames(3)
        path = os.path.join(shots, f"i18n_{tag}{'_640' if small else ''}_{name}.png")
        cmd("screenshot " + path)
        return path

    want = "de" if lang == "auto" else lang
    tag = want if lang != "auto" else "auto-de"
    # Character select: the co-op lobby, then a game of two (its party is the warp's).
    start("--start-screen", "charselect")
    shown, text = (cmd("wz lang player-seat").splitlines()[0].split("\t") + [""])[:2]
    assert shown == want and text == EXPECT[want][1], (lang, shown, text)
    cmd("pad 0 plug")
    cmd("pad 1 plug")
    frames(30)
    press(1, "a")                                   # the second pad joins: its roster
    shot("lobby")
    press(1, "a")                                   # A on Beta (Alpha is player 1's)
    shot("ready")
    cmd("key Return")
    wait("in the game", lambda: "screen=ingame" in cmd("state"))
    frames(40)
    stop()
    # A warp start: the warp menu, its Players and Game mode pages, the upload questions.
    start("--warpzone-warp")
    cmd("pad 0 plug")
    cmd("pad 1 plug")
    wait("warped into the game", lambda: "screen=ingame" in cmd("state"), 30)
    frames(40)
    press(0, "start")
    wait("the warp menu", lambda: wz()["menu"] == "1")
    menu = shot("menu")
    press(0, "rightshoulder")
    wait("its Players page", lambda: wz()["page"] == "1")
    shot("players")
    press(0, "b")
    wait("back", lambda: wz()["page"] == "0")
    press(0, "y")
    wait("the Game mode page", lambda: wz()["page"] == "3")
    shot("mode")
    press(0, "b")
    wait("back", lambda: wz()["page"] == "0")
    press(0, "b", hold=70)                          # held: quit to character select
    wait("character select", lambda: "screen=charselect" in cmd("state"), 20)
    wait("the upload questions", lambda: int(wz()["prompts"]) >= 1, 10)
    shot("upload")
    prompt = cmd("wz prompts").splitlines()[0].split("\t")[2]
    assert "Beta" in prompt or "Alpha" in prompt, prompt
    stop()
    with open(menu, "rb") as f:
        return hashlib.sha256(f.read()).hexdigest(), prompt

seen = {}
for lang in EXPECT:
    seen[lang] = run(lang)
    print(f"{lang}: ok: {seen[lang][1]}")
assert len({menu for menu, _ in seen.values()}) == len(seen), "two languages drew the same warp menu"
assert len({prompt for _, prompt in seen.values()}) == len(seen), "two languages asked the same upload question"
run("auto", "de_DE.UTF-8")
print("auto (LANG=de_DE): ok")
print(f"OK: our text in {len(EXPECT)} languages, following the launcher's (screens in {shots})")

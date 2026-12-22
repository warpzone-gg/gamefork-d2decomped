#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fork (Diablo 2 Couch): d2d loads the mod set chosen in the Warpzone launcher.

Usage: couch_mods_d2d.py <path-to-d2d>

Offline, in its own WARPZONE_HOME: the launcher's mod store as warpzone-core
writes it (mods/diablo2-couch/<name>/<version>/files + warpzone-installed.json,
active.lock.json with the load order). d2d must load the installed mods in
that order above the game's MPQs, skip one that is not installed, reach the
game, and with --mod none load none. What a mod changes in the tables is
test_couch_mods' part. Skips without the MPQs.
"""
import atexit, json, os, platform, socket, struct, subprocess, sys, tempfile, time

d2d = sys.argv[1]
data = os.environ.get("D2_MPQ_DIR") or os.path.expanduser("~/Workspace/private/diablo2")
if not os.path.exists(os.path.join(data, "d2data.mpq")):
    print(f"SKIP: {data}/d2data.mpq not found")
    sys.exit(77)
patch = os.environ.get("D2_PATCH_INSTALLER")
sock_path = os.path.join(tempfile.gettempdir(), f"d2d_mods_{os.getpid()}.sock")
proc = None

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
    return out.decode()

def frames(n):
    frame = lambda: int(cmd("info").split("frame=")[1].split()[0])
    want, deadline = frame() + n, time.time() + 20 + n / 10
    while frame() < want:
        assert time.time() < deadline, f"stuck waiting for frame {want}"
        time.sleep(0.005)

def install(store, name, version, files, extracted=True):
    """One installed version, laid out like warpzone-core's ModStore."""
    folder = os.path.join(store, name, version)
    for rel, text in files.items():
        path = os.path.join(folder, "files" if extracted else "", rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)
    sha = f"{abs(hash((name, version))):064x}"[-64:]
    with open(os.path.join(folder, "warpzone-installed.json"), "w") as f:
        json.dump({"name": name, "version": version, "sha256": sha, "size": 1, "category": "data",
                   "game_version": "*", "dependencies": [], "file": f"{name}_{version}.zip", "extracted": extracted}, f)
    return {"name": name, "version": version, "sha256": sha, "size": 1, "category": "data"}

home = tempfile.mkdtemp(prefix="d2d_mods_")
user = os.path.join(home, "Library/Preferences/d2d" if platform.system() == "Darwin" else ".config/d2d")
os.makedirs(os.path.join(user, "save"))
with open(os.path.join(user, "d2d.cfg"), "w") as f:
    f.write(f"patch = {patch}\n" if patch and os.path.exists(patch) else "")
wz_home = os.path.join(home, "warpzone")
store = os.path.join(wz_home, "mods", "diablo2-couch")
lock_mods = [
    install(store, "couch-test-base", "1.0.0", {"data/global/excel/couchtest.txt": "a\tb\r\n1\t2\r\n"}),
    install(store, "couch-test-top", "2.1.0", {"data/local/couchtest.txt": "top\r\n"}),
    {"name": "couch-test-missing", "version": "1.0.0", "sha256": "0" * 64, "size": 1, "category": "data"},
]
with open(os.path.join(store, "active.lock.json"), "w") as f:
    json.dump({"format": 1, "game": "diablo2-couch", "game_version": "0.0.18", "mods": lock_mods,
               "order": ["couch-test-base", "couch-test-missing", "couch-test-top"], "hash": "x"}, f)
env = dict(os.environ, HOME=home, WARPZONE_HOME=wz_home, WARPZONE_SERVER="http://127.0.0.1:9",
           WARPZONE_DEFAULT_SERVER="http://127.0.0.1:9", WARPZONE_FEDERATION="off")
log_path = os.path.join(user, "d2d.log")

def run(*extra):
    global proc
    if os.path.exists(sock_path):
        os.remove(sock_path)
    proc = subprocess.Popen([d2d, "--headless", "--seed", "3", "--data", data, "--devctl", sock_path,
                             "--start-screen", "ingame", "--start-class", "1", "--start-name", "Modder", "--no-save", *extra], env=env)
    atexit.register(lambda p=proc: p.poll() is None and p.kill())
    for _ in range(400):
        if os.path.exists(sock_path):
            break
        assert proc.poll() is None, "d2d exited during startup"
        time.sleep(0.1)
    deadline = time.time() + 60
    while "screen=ingame" not in cmd("state"):
        assert time.time() < deadline, "never reached the game"
        frames(5)
    frames(20)
    cmd("quit")
    proc.wait(timeout=30)
    with open(log_path, encoding="utf-8", errors="replace") as f:
        return f.read()

log = run()
lines = [line for line in log.splitlines() if "mod" in line.lower()]
print("\n".join(lines))
base = os.path.join(store, "couch-test-base", "1.0.0", "files")
top = os.path.join(store, "couch-test-top", "2.1.0", "files")
assert "Warpzone mod: couch-test-base 1.0.0" in log and "Warpzone mod: couch-test-top 2.1.0" in log, log
assert "couch-test-missing 1.0.0 is not installed" in log, log
assert "Mods: 2" in log, log
# Pushed highest first: the last in load order above the first, both above the patch and d2exp.
at_top, at_base = log.find(f"Mod: {top} (loose files"), log.find(f"Mod: {base} (loose files")
at_exp = log.find("Loading: d2exp.mpq")
assert 0 <= at_top < at_base < at_exp, (at_top, at_base, at_exp)

log = run("--mod", "none")
assert "Warpzone mod:" not in log and "Mods:" not in log, log
print("couch mods d2d: ok")

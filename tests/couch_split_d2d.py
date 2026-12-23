#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fork (Diablo 2 Couch): the split view (apps/d2d/session/couch_views.cpp).

Usage: couch_split_d2d.py <path-to-d2d> [640x480]

Two pads in a headless co-op game (coop_d2d.py's setup). F switches to the
split view: the screen is two halves with a seam, each its own camera, and
the party may spread past the shared leash. A partner's panel takes the whole
screen again. F once more: the shared view, the party gathered on one screen.
With 640x480, the same in game.exe's smaller in-game screen (`resolution = 0`).
Skips without the MPQs.
"""
import atexit, os, struct, subprocess, sys, tempfile, time

import devctl_client

d2d = sys.argv[1]
data = os.environ.get("D2_MPQ_DIR") or os.path.expanduser("~/Workspace/private/diablo2")
if not os.path.exists(os.path.join(data, "d2data.mpq")):
    print(f"SKIP: {data}/d2data.mpq not found")
    sys.exit(77)   # ctest's SKIP_RETURN_CODE (tests/CMakeLists.txt)

home = tempfile.mkdtemp(prefix="d2d_split_")
user, env = devctl_client.isolated(home)   # the user dir d2d uses, on every OS
saves = os.path.join(user, "save")
os.makedirs(saves)
for index, name in enumerate(["Alpha", "Beta", "Gamma"]):   # expansion softcore, newest first: Alpha
    b = bytearray(0x2FD)
    struct.pack_into("<III", b, 0, 0xAA55AA55, 96, len(b))
    b[0x14:0x14 + len(name)] = name.encode()
    b[0x24], b[0x28], b[0x2B] = 0x20, index + 1, 10
    struct.pack_into("<I", b, 0x30, 1_000_000 - index)   # last played
    with open(os.path.join(saves, name + ".d2s"), "wb") as f:
        f.write(b)
    stamp = 2_000_000_000 - index * 60     # char select lists newest file time first (FUN_00438ad0)
    os.utime(os.path.join(saves, name + ".d2s"), (stamp, stamp))
small = sys.argv[2:] == ["640x480"]
patch = os.environ.get("D2_PATCH_INSTALLER")
with open(os.path.join(user, "d2d.cfg"), "w") as f:
    if patch and os.path.exists(patch): f.write(f"patch = {patch}\n")
    if small: f.write("resolution = 0\n")

sock_path = os.path.join(tempfile.gettempdir(), f"d2d_split_{os.getpid()}.sock")
proc = subprocess.Popen([d2d, "--headless", "--no-save", "--seed", "3", "--data", data, "--devctl", sock_path, "--start-screen", "charselect"],
                        env=env, stdout=open(os.path.join(home, "d2d.log"), "w"), stderr=subprocess.STDOUT)
atexit.register(lambda: proc.poll() is None and proc.kill())

def cmd(line):
    with devctl_client.connect(sock_path, 10) as s:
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

def players():
    rows = [line.split("\t") for line in cmd("debug players").splitlines() if "\t" in line]
    return {row[1]: (float(row[2]), float(row[3]), int(row[4])) for row in rows}

import struct as _struct, zlib

def log(): return open(os.path.join(home, "d2d.log"), errors="replace").read()

def png_pixels(path):
    """RGB(A) rows of a non-interlaced 8-bit PNG (devctl's screenshot)."""
    data = open(path, "rb").read()
    at, chunks = 8, {}
    idat = b""
    while at < len(data):
        size, kind = _struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        if kind == b"IHDR": width, height, depth, colour = _struct.unpack(">IIBB", body[:10])
        if kind == b"IDAT": idat += body
        at += 12 + size
    channels = {2: 3, 6: 4}[colour]
    raw, rows, prev = zlib.decompress(idat), [], bytearray(width * channels)
    stride = width * channels
    for y in range(height):
        line = raw[y * (stride + 1):(y + 1) * (stride + 1)]
        kind, row = line[0], bytearray(line[1:])
        for i in range(stride):
            a = row[i - channels] if i >= channels else 0
            b = prev[i]
            c = prev[i - channels] if i >= channels else 0
            if kind == 1: row[i] = (row[i] + a) & 255
            elif kind == 2: row[i] = (row[i] + b) & 255
            elif kind == 3: row[i] = (row[i] + (a + b) // 2) & 255
            elif kind == 4:
                p = a + b - c; pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                row[i] = (row[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(row); prev = row
    return width, height, channels, rows

def seam(path):
    width, height, channels, rows = png_pixels(path)
    x = width // 2 - 1
    # Dark gold (0x3c, 0x2c, 0x10) through the display ramp (upstream ce1f3869 ramps the
    # frame as it is shown), so one gold colour down the column rather than exact values.
    column = [tuple(rows[y][x * channels:x * channels + 3]) for y in range(0, height, 7)]
    top = max(set(column), key=column.count)
    gold = top[0] > top[1] > top[2] and top[0] < 0x80
    return gold and column.count(top) >= 0.9 * len(column)   # an overlay (a toast, the cursor) may cross it

def spread(party):
    iso = [((x - y) * 80, (x + y) * 40) for x, y, _ in party.values()]
    return max(p[0] for p in iso) - min(p[0] for p in iso), max(p[1] for p in iso) - min(p[1] for p in iso)

def press(pad, button):
    cmd(f"pad {pad} {button} down"); frames(3)
    cmd(f"pad {pad} {button} up"); frames(3)

for _ in range(400):
    if os.path.exists(sock_path): break
    assert proc.poll() is None, "d2d exited during startup"
    time.sleep(0.1)
frames(1)
cmd("pad 0 plug"); frames(5)
cmd("key Return"); frames(40)                 # Alpha
cmd("pad 2 plug"); frames(10)
press(2, "a")                                  # Beta joins
assert set(players()) == {"Alpha", "Beta"}, players()
shots = os.environ.get("SPLIT_SHOTS", home)
if small: shots = os.path.join(shots, "640x480"); os.makedirs(shots, exist_ok=True)

shared = os.path.join(shots, "split-shared.png")
cmd("screenshot " + shared); frames(2)
assert not seam(shared), "a seam in the shared view"
assert png_pixels(shared)[1] == (480 if small else 600), png_pixels(shared)[:2]

cmd("key F"); frames(10)
assert "couch: the split view" in log(), log()[-2000:]
split = os.path.join(shots, "split-two.png")
cmd("screenshot " + split); frames(2)
assert seam(split), "no seam in the split view"
# The halves' horizontal seam is not there with two: the frame's own height, not 600 rows.
width, height, channels, rows = png_pixels(split)
assert len(rows) == height and len(rows[-1]) == width * channels

# Beta walks off far: past the shared leash, still held by the split one.
# (Down-left, then down: the open way out of the camp from where seed 3 starts them.)
for ax, ay in [(-1, 1), (0, 1)]:
    cmd(f"pad 2 axis leftx {ax}"); cmd(f"pad 2 axis lefty {ay}"); frames(240)
cmd("pad 2 axis leftx 0"); cmd("pad 2 axis lefty 0"); frames(10)
wide, tall = spread(players())
assert wide > 620 + 40 or tall > 380 + 40, (players(), wide, tall)
assert wide <= 2400 + 60 and tall <= 1200 + 60, (players(), wide, tall)
far = os.path.join(shots, "split-apart.png")
cmd("screenshot " + far); frames(2)
assert seam(far)

# A partner's panel (Start's list, the inventory) takes the whole screen.
press(2, "start"); press(2, "dpdown"); press(2, "a"); frames(5)
panel = os.path.join(shots, "split-panel.png")
cmd("screenshot " + panel); frames(2)
assert not seam(panel), "the panel's screen is split"
press(2, "b"); frames(5)

# Back to the shared view: the party comes together on one screen.
cmd("key F"); frames(10)
assert "couch: the shared view" in log()
wide, tall = spread(players())
assert wide <= 620 + 40 and tall <= 380 + 40, (players(), wide, tall)
back = os.path.join(shots, "split-back.png")
cmd("screenshot " + back); frames(2)
assert not seam(back)
cmd("quit")
proc.wait(20)
print("ok: the split view")

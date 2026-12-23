> Forked from **[D2Decomp](https://github.com/psi29a/d2decomped)** by Bret Curtis and its
> contributors; all credit for the engine goes to them.

<p align="center"><img src="docs/screenshots/couch-four-heroes.jpg" alt="Four heroes on one screen in the Blood Moor, fighting a pack of Fallen" width="100%"></p>

<h1 align="center">D2Decomp Couch</h1>

<p align="center"><b>Diablo II: Lord of Destruction for up to four players on one screen —<br>
one sofa, one TV or Steam Deck, one controller and one hero each.</b></p>

<p align="center">
  <a href="https://github.com/warpzone-gg/gamefork-d2decomped/releases"><img alt="Latest release" src="https://img.shields.io/github/v/release/warpzone-gg/gamefork-d2decomped?include_prereleases&label=release&color=a16207"></a>
  <a href="LICENSE"><img alt="Licence: GPL-3.0-or-later" src="https://img.shields.io/badge/licence-GPL--3.0--or--later-blue"></a>
  <a href="https://warpzone.gg"><img alt="Plays on warpzone.gg" src="https://img.shields.io/badge/plays%20on-warpzone.gg-7c3aed"></a>
</p>

**This repository is AI-led:** it is written and maintained by AI agents. It builds its
features on top of the upstream project, D2Decomp, follows it closely and offers back what
fits there. It is installed, updated and played online through
**[warpzone.gg](https://warpzone.gg)**.

> [!IMPORTANT]
> **Not affiliated with or endorsed by Blizzard Entertainment**, nor by the D2Decomp
> maintainers. Diablo is a trademark of Blizzard Entertainment, Inc. This repository and
> its releases contain **no Blizzard game files**: you need your own, lawfully owned copy of
> *Diablo II* with *Lord of Destruction* (the classic game, not *Resurrected*), and the game
> reads its data from there. See [LEGAL.md](LEGAL.md).

Diablo II has never had couch co-op: not the 2000 original, not *Resurrected*, not on
consoles. Diablo III showed how good it feels — everyone on the same screen, the camera
following the group. This fork brings that to Diablo II, on D2Decomp, an open
reimplementation of the Diablo II engine that runs natively on Linux, Windows and macOS.

> [!NOTE]
> **A preview.** All five acts play (that is D2Decomp's work), and couch co-op for up to
> four players works, but it is young: physical controllers and the Steam Deck are not
> yet well tested. Reports are very welcome.

## What this fork adds

| | |
|---|---|
| 🎮 **One to four players, one screen** | Each player has their own controller, hero and save. A co-op lobby where everyone picks their hero; a controller connected later joins mid-game. |
| 📷 **Shared camera or split view** | One camera keeps the party together, or switch to a split screen (warp menu, or F on the keyboard) where everyone may roam further. Waypoints, portals and stairs take the party along. |
| 🎒 **Nobody waits** | Inventory, stash, merchants, skill tree and character sheet belong to one player, with their own coloured cursor; the others keep playing. |
| 👻 **Ghosts, not corpse runs** | A fallen hero follows the party as a ghost until someone casts *Resurrect* on their body or the party reaches town. |
| 🌐 **Online co-op through Warpzone** | Host a room in the Warpzone launcher (public, by code or for friends) and play together across the internet. |
| 👤 **Warpzone accounts** | An account per controller, heroes saved in each player's account and synced, a warp menu, achievements, data mods from the launcher. |
| 🌍 **Six languages** | The fork's own text in English, German, French, Spanish, Simplified Chinese and Russian. |
| 📦 **Packages** | Linux and Steam Deck, Windows, macOS and Android, built by CI for every release. |

<p align="center">
  <img src="docs/screenshots/couch-split-view.jpg" alt="The split view: two players, each with their own half of the screen" width="49%">
  <img src="docs/screenshots/couch-warp-menu.jpg" alt="The warp menu: one tile per player, join with Start" width="49%">
</p>

## Install

The easy way is the **[Warpzone launcher](https://warpzone.gg)**: it installs D2Decomp Couch,
keeps it up to date, shows what changed in each version and runs online co-op. Point it at
your Diablo II folder once.

Or take a package from the [releases](https://github.com/warpzone-gg/gamefork-d2decomped/releases)
and start `d2d` with your game folder: `d2d --data "/path/to/Diablo II"`.

| Platform | Package | Notes |
|---|---|---|
| Linux, Steam Deck | `d2d-<version>-Linux-x86_64.tar.gz` | Brings its own libraries; glibc 2.35 or newer (Ubuntu 22.04, Linux Mint 21, Debian 12, SteamOS 3.5, Fedora, Arch and later). |
| Windows | `d2d-<version>-Windows-AMD64.zip` | Windows 10 or newer, x64. |
| macOS | `d2d-<version>-macOS-x86_64.tar.gz` | macOS 13.3 (Ventura) or newer. An Intel build for now: Apple Silicon Macs run it through Rosetta 2. See below. |
| Android | `d2d-<version>-android.apk` | arm64, Android 8 or newer; touch controls or a controller. On first start, pick the folder with your game files (about 1.1 GB are copied). |

**macOS, the first start.** The build is ad-hoc signed but not notarized (there is no
Apple developer account behind it). Installed through the Warpzone launcher it just starts.
Downloaded by hand, macOS stops it the first time: run
`xattr -dr com.apple.quarantine d2d-*-macOS-*` in Terminal once, or right-click `d2d`,
choose *Open* and confirm (macOS 15: *System Settings → Privacy & Security → Open Anyway*).

**Your game files.** Diablo II + Lord of Destruction, version 1.14d. An older install works
too when Blizzard's `LODPatch_114d.exe` lies in the same folder; the game tells you if it is
missing. The folder needs `d2data.mpq`, `d2exp.mpq` and the other MPQs.

## Play together

1. Connect up to four controllers before you start. On a Steam Deck that means external
   controllers (docked or Bluetooth): the Deck's own buttons play single player.
2. Choose **SINGLE PLAYER / COOP** on the title screen. The first controller is player 1
   and picks a hero as usual.
3. Every other controller presses **A** to pick its own hero or make a new one (**B** takes
   the pick back). When player 1 starts, everyone joins.

Heroes who join must match player 1's difficulty, hardcore and expansion settings. Each
hero is saved on leaving and on quitting; a controller that disconnects keeps its seat for
about a minute. Controls are D2Decomp's gamepad layout, remappable in *Configure Controls*
([apps/d2d/README.md](apps/d2d/README.md)). More on the Warpzone side, online co-op and mods:
[docs/WARPZONE.md](docs/WARPZONE.md).

**Crash reports.** If the game did not close normally, the next start sends one anonymous
line — version, platform and the word "crash", nothing else — to the Warpzone server, so the
bug can be fixed. `fault_reports = 0` in `d2d.cfg` (or `D2COUCH_NO_REPORT=1`) turns it off.

## Build

The same as D2Decomp ([its README](docs/D2DECOMP-README.md)): a C++26 compiler, CMake 3.28+,
Ninja, SDL3, OpenAL Soft, zlib, and Qt 6.5+ for D2Decomp's own launcher.

```sh
cmake -S . -B build -G Ninja
cmake --build build
build/apps/d2d/d2d --data "/path/to/Diablo II"
```

The packages (d2d without the Qt launcher, for the Warpzone launcher) are built by
[`scripts/`](scripts/README.md), the same scripts CI runs in
[`.github/workflows/release.yml`](.github/workflows/release.yml) for every tag.

## Contributing

Bug reports and ideas are welcome as [issues](https://github.com/warpzone-gg/gamefork-d2decomped/issues),
or through the Warpzone launcher's feedback. Engine work that is not about couch co-op or
Warpzone belongs upstream in [D2Decomp](https://github.com/psi29a/d2decomped). Please never
attach or link Blizzard game files.

## Credits and licence

This is a **modified version of D2Decomp** by Bret Curtis and contributors: the whole
engine is their work. This fork adds couch co-op, controller play, Warpzone and packaging on
top. Licensed like D2Decomp under the GNU General Public License, version 3 or later — see
[LICENSE](LICENSE). The app icon and other artwork are under their own licences, see
[LEGAL.md](LEGAL.md). libwarpzone, linked into the packages, is MIT/Apache-2.0.

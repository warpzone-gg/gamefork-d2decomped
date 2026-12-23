# Changelog

What changed for players in each D2Decomp Couch (formerly Diablo 2 Couch) version (previews while the couch co-op
is young). The Warpzone launcher shows these notes with every update.

## v0.0.30 (2026-12-23)

- The game is now listed as D2Decomp Couch, "Engine for Diablo II: Lord of Destruction game
  files", so the launcher and warpzone.gg make clear that it is an open-source engine that
  plays your own copy, not an official release.
- 640x480: the Video Options' Resolution now has the original's smaller in-game screen
  (from D2Decomp). The split view, the warp menu and the couch's notices fit it too.
- From D2Decomp: a death by another player (or their minion) costs no experience; the Rite
  of Passage gives its experience as in the original; quests, waypoints and skills are
  saved as the original writes them; Dragon Talon's first two kicks land together, Lightning
  Strike, Feral Rage, Maul and Grim Ward work as in the original, monsters can land critical
  hits, floor spikes strike, wells fill again, and quests are shared with the party.
- Android: the app is now called D2Decomp on your home screen and its start screen.
- Warp menu: at 640x480 a player's tile wraps long words (class names, "to join" in some
  languages) instead of running past its edge.
- Online co-op: this version still meets v0.0.29 online.

## v0.0.29 (2026-12-22)

- Diablo 2 Couch is now open source: the code is on GitHub at
  [warpzone-gg/gamefork-d2decomped](https://github.com/warpzone-gg/gamefork-d2decomped),
  where you can also report bugs.
- macOS: a first build for Macs (macOS 13.3 Ventura or newer) through the Warpzone launcher.
  It is an Intel build for now, which Apple Silicon Macs run through Rosetta 2. It has not
  been played on a real Mac yet, so tell us how it goes.
- From D2Decomp (the engine this is built on): missiles fly in arcs and bounce as in the
  original, and Leap jumps right; Hydra, Wake of Fire, Thunder Storm and the curse rings
  look and hit as in the original; many monsters and bosses pick their targets as the
  original does (Diablo, Baal, Nihlathak, the Act III fetishes and more); a Storm shrine
  and a corpse's experience count as in the original; a dropped Horadric Cube empties into
  your inventory; Andariel's portal and the Countess's chest open only on the first clear.
- Online co-op: everyone in a room needs this version; the launcher updates by itself.

## v0.0.28 (2026-12-21)

- Friends: host a room for *Friends only* in the launcher and only your Warpzone friends
  see it; they join with *Join their game* in the launcher's Friends tab. The room's line
  in the game says it is for friends. Anybody else is turned away.
- From D2Decomp (the engine this is built on): the Countess's death mist and Diablo's
  fire walls look as in the original, the Horadric Cube flashes on Transmute, a blunt
  weapon's tooltip shows its +50% damage to undead, a merchant's window opens on their
  own tab, an identified charm counts at once, picked-up scrolls go into the right tome,
  and the quest log closes with Esc.
- Online co-op: v0.0.27 and this version can still play together.

## v0.0.27 (2026-12-20)

- Controllers: every controller now uses the skill-button layout. A, B, X, Y and the
  shoulder buttons cast the skills you put on them, the right trigger is the main skill,
  View opens the skill wheel and Start opens the list of screens (inventory, character,
  skills, map …). The older layout, where A attacked and Y opened the inventory, is gone.
- Clicking the right stick now also takes cave entrances and stairs.
- From D2Decomp (the engine this is built on): many monsters and bosses fight closer to the
  original (auras, curses, Taunt, Holy Freeze and Conviction on mercenaries, healing,
  teleporting), item bonuses such as chance to cast, life after a kill and the auras of
  your gear now work, Druid wolf and bear forms look and swing right, Meteor and Blizzard
  look as in the original, Act I's river and staked corpses are back, the way to Duriel
  reopens after loading, and big levels no longer stutter as you walk.
- The game now checks for Diablo II version 1.14d. If your install is older, put Blizzard's
  LODPatch_114d.exe into the game folder; the game tells you if it is missing.
- Data mods keep working: a mod's .txt tables still count.
- Online co-op: everyone in a room needs this version; the launcher updates by itself.

## v0.0.26 (2026-12-06)

- From D2Decomp (the engine this is built on): many skills closer to the original
  (Hurricane, Fist of the Heavens, Vengeance, Thorns, Charge, Blade Shield, Redemption and
  more), items left on the ground now disappear after a while as in the original, roofs
  fade under your hero in more places, Act III stashes, Act IV trapped souls and Act V evil
  urns can be opened, and "Always Run" is remembered for your next game.
- Players who turn hostile on each other in an online game can now fight; players on one
  couch always stay one party.
- Online co-op: everyone in a room needs this version; the launcher updates by itself.

## v0.0.25 (2026-11-30)

- Android: the Back button (or the back gesture) now works like Esc: in the game it
  closes an open window (inventory, skills, a merchant …) and otherwise opens the game
  menu; in the menus outside the game it goes back one screen. The touch controls stay
  on screen; before, Back swapped them for the mouse cursor.
- From D2Decomp (the engine this is built on): monster auras and curses closer to the
  original, magic resistance, ground item names over the map, the class's inventory grid
  in shops, a new character's starting items placed as in the original, and saves that
  can no longer be left half-written.
- Online co-op: everyone in a room needs this version (players on one LAN game now share
  a party); the launcher updates by itself.

## v0.0.24 (2026-11-28)

- Android: the game now fills the whole screen (no status or navigation bar), stays in
  landscape either way up, and the game view is as wide as your screen, so the touch
  controls sit at its edges instead of over the picture. Set `widescreen = 0` in d2d.cfg
  for the classic 800x600 view.
- Android: the cloud-save question (upload, always, not now) can now be answered by
  tapping its answers; a mouse click works too.
- Android: a proper launcher icon that fits your phone's icon shape (no more white circle
  around a small icon), with a themed version on Android 13 and newer.
- Android: no green frame around the game after pressing Back or using a keyboard or
  controller.
- Android: closing the game from the recent apps, or the launcher restarting it, no longer
  counts as a crash.
- Touch controls: the words under the round buttons (Inv, Quest, Map, Belt …) sit higher,
  inside the ring.
- From D2Decomp (the engine this is built on): touch and controller casts aim directly
  where you point, plus more skills and monsters closer to the original game.
- Online co-op: everyone in a room needs this version (the engine's network game changed);
  the launcher updates by itself.

## v0.0.23 (2026-11-28)

- Android (first preview): the Warpzone launcher for Android phones and tablets can now
  install Diablo 2 Couch (arm64, Android 8 or newer). On the first start, choose the folder
  with your Diablo II: Lord of Destruction files; the game copies what it needs (about
  1.1 GB) into its own folder. Warpzone can send the files from your PC: they land in
  Download/Warpzone/diablo2-couch, where the folder picker opens. Play with touch or a
  controller. This build has not been tried on a real phone or tablet with the game yet,
  so expect rough edges.
- From D2Decomp (the engine this is built on): touch controls are complete (HUD, belt,
  bindings, trading and shop gestures), a loot chooser for touch and controllers, and
  many quests, skills (Whirlwind among them), effects and monsters behave closer to the
  original game.
- Online co-op: everyone in a room needs this version (the engine's network game changed);
  the launcher updates by itself.

## v0.0.22 (2026-11-23)

- Online co-op with players on the couch: the host's couch partners and the friends who
  join online now share the game's four places properly. A fifth player can no longer
  slip in; a controller on the couch that picks a hero while the game is full simply
  keeps its choice open and joins as soon as someone leaves.
- The host's own screen now shows the room's code and how many have joined, instead of
  "waiting for the room's host".
- From D2Decomp (the engine this is built on): controllers and touch show where a held
  attack or a teleport will land; a second co-op leash keeps players together after leaps
  and knockbacks; the Party button works in joined games; Baal teleports as in the original;
  many skills, pets and monsters now behave closer to the original game.
- Online co-op: everyone in a room needs this version (the engine's network game changed);
  the launcher updates by itself.

## v0.0.21 (2026-11-20)

- Split view: on one screen, each player can now have their own part of the screen with
  their own camera — two halves for two players, quarters for three or four. Switch
  between the shared screen and the split view on the warp menu's Game mode page
  (row "View"), or with F on the keyboard during the game. In the split view the party may
  wander much further apart (still on the same level); opening an inventory, a shop or
  another menu shows the whole screen as before. Back to the shared view, everyone comes
  together at the first player.
- Spectators: press Watch on a running online game in the Warpzone launcher to watch it
  without a hero of your own. You see what the host sees, the players are not slowed
  down, and nothing is saved or earned on your side. Up to four can watch a game. A host
  decides who may watch in the launcher's host settings (friends by default).
- Achievements now have their own icons in the Warpzone launcher (a crown for each act,
  in the colour of its difficulty; levels, the first quest and the party ones). Needs a
  current launcher.
- Online co-op: everyone in a room needs this version; the launcher updates by itself.

## v0.0.20 (2026-11-20)

- Character select lists your heroes newest first, as in the original game. Heroes moved
  into your Warpzone account from before keep their order.
- The life and mana text on the globes and the "hireling" hint are now remembered per
  player account, like the other options.
- From D2Decomp (the engine this is built on): many fixes from the original game — combat
  (melee reach, absorb, curses, auras, summons and mercenaries, Frozen Orb and other
  missiles), monsters (rising Horde, flying takeoff, immunities on the life bar), items
  (affixes, item levels above 99), the chat box and its history, Light Quality, and
  smoother online and network games (monster sounds, animations, pet portraits).
- Online co-op: everyone in a room needs this version; the launcher updates by itself.

## v0.0.19 (2026-11-18)

- Online co-op, first version: play with friends on other networks through Warpzone.
  One player presses Host on this game's page in the Warpzone launcher and picks a hero;
  once the host is in the game, the others press Join on that room (or type its code)
  and pick their own hero on character select. Up to four heroes in one game, each
  player on their own screen, as in the TCP/IP menu's network game. The room's code and who is in it show at the top.
- Online players each bring one hero; couch partners of a joining player cannot come along
  yet. Mods are not passed on to joining players.
- Fixed: answering a cloud-save question with Esc no longer also leaves character select.

## v0.0.18 (2026-11-16)

- Mods: Diablo II data mods now load. Pick them in the Warpzone launcher's Mods tab and
  start the game: their changed tables (items, drops, monsters, skills, cube recipes…),
  strings and graphics are used, in the order the launcher shows. Mods that are `.mpq`
  files or loose `.txt` files (the `-direct -txt` layout) both work.
- Mods that need PlugY or other add-on DLLs do not work, and a shared stash is not here
  yet. A mod that adds or changes items can leave heroes that only load with it: keep a
  separate hero for big mods.
- Without the launcher: `--mod <folder or .mpq>` (more than one: the last wins).

## v0.0.17 (2026-11-16)

- Six languages: the couch's own text (co-op lobby, account lines, cloud-save questions,
  the warp menu and its pages, achievement names) now follows the Warpzone launcher's
  language: English, German, French, Spanish, Simplified Chinese or Russian. Achievement
  names and descriptions in the launcher are in all six too. Diablo II's own text stays
  in the language of your game copy.
- From D2Decomp (the engine this is built on): network play between two d2d games (Host
  and Join in the TCP/IP menu), a reworked controller layout with a skill radial and
  button assignments, a skill target's life bar for controllers, gamma and contrast
  settings, and many fixes from the original game.

## v0.0.16 (2026-11-14)

- Achievements: every player earns their own on their Warpzone account, offline too, and
  the launcher shows them. 23 to earn: the first quest, each act's last boss on Normal,
  Nightmare and Hell, character levels 10 to 99, and two for the couch: an act's last boss
  falling with two (or four) heroes in the game.
- What your heroes already did counts: the first time you play one, it earns what it has
  done so far. Guests earn nothing.
- A new achievement shows for a few seconds at the top of the screen with the player's
  number.

## v0.0.15 (2026-11-08)

- Warp menu, as in every Warpzone game: Quit to menu needs B or Q held for 0.8 s, with a
  ring that fills while you hold it (a tap no longer quits). START, A, Esc or Enter resume.
- Y / M opens a Game mode page: pick Normal, Nightmare or Hell (as far as every hero in
  the game has unlocked it) and the game is saved and starts again on that difficulty.
  Diablo II's own menu (options, save and exit) is the last entry there.
- The first warp no longer stops at character select: it plays your newest hero, or makes
  a new one named after your account when you have none yet.
- Closing the warp menu with Esc or Enter no longer opens the game menu or the chat line.

## v0.0.14 (2026-11-07)

- Every Warpzone account has its own heroes and its own game options (automap, mini
  panel, controls). Player 1's account decides which: switching player 1's account on
  character select switches the heroes and options at once, and the next start and the
  launcher follow it. Display, volumes and the game folder stay the machine's.
- Your existing heroes and options move to the first account that starts this version
  (the old folder stays untouched as a backup).
- Co-op partners still choose from player 1's heroes; a hero a partner played is also
  kept in that partner's own account and appears there next time, newest copy first.

## v0.0.13 (2026-11-06)

- Engine updates from D2Decomp, closer to the original game:
  - Shops: stack prices (arrows, bolts, throwing weapons) and their repair or refill
    costs match the original; Repair All repairs only the worn items you have equipped,
    paying for everything at once or doing nothing.
  - Combat: monster blows take your flat damage reduction before resistances; Energy
    Shield absorbs before resistances; Blessed Hammer deals its extra damage to undead
    and demons and takes Concentration's bonus; mana is paid on the cast frame.
  - New characters start with full stacks and their first skill slot as in the original.
  - Running out of stamina, chest traps, trap doors, shrines and Tyrael leaving the tombs
    behave like the original; menu text wraps and sits where it should.
  - Controller button labels follow the controller of the player using the menu in co-op.

## v0.0.12 (2026-11-05)

- Warpzone accounts per player: on character select every controller shows whose account
  it plays. Press View (Tab on the keyboard) to switch account, make a new one or enter a
  link code; choosing an account picks that player's last hero.
- Your heroes travel with your account: when a game ends, each hero is kept in its own
  player's cloud saves (you are asked once, or choose "Always"). On another machine your
  heroes come down by themselves; if the cloud copy is newer you choose which to keep, and
  the replaced save is backed up. Everything still works offline.
- Warp: started with the launcher's ⚡ Warp button, the game skips the menus and puts the
  last party straight back in. Start opens the warp menu (the game pauses): every player's
  hero, the game menu, switching to another game, the players page, and holding B to leave.
- If a co-op player's controller disconnects, the game pauses and waits; plug it back in
  and play continues. Another controller can join the running game with Start.
- The launcher's display and volume settings now apply, and button hints show your
  controller's buttons (or keys, when you play on the keyboard).

## v0.0.11 (2026-11-04)

- Engine updates from D2Decomp: many combat fixes closer to the original (Teleport lands
  on a free spot near where you aimed, mana costs, Redemption, thrown weapons, Dragon Tail
  and other Assassin kicks, Frozen Armor, cold chill on melee hits, Armageddon and
  Hurricane, monsters getting stronger with more players past Normal).
- Chat, the quest log and the mini-panel behave like the original (button tooltips, the
  chat caret and line limit); vendors no longer restock an item you sold with a filled
  socket or while gambling.

## v0.0.10 (2026-11-03)

- Co-op through Act V: the whole party follows player 1 through Tyrael's portal to
  Harrogath, into the Ancients' fight, down the Worldstone Keep and through Baal's portal.
  Every hero there gets Baal's kill, the Rite of Passage (level 20 and up, as in the
  original) and Act V's progress in their own save.
- Waypoints in co-op: when one player activates a waypoint, it is now activated for every
  hero in the party (you all stand on the same screen anyway), so nobody has to walk over
  and touch it again. Reaching a new act also moves every hero's save to that act.
- Engine updates from D2Decomp: many fixes to combat (freezing, chill, Glacial Spike, Fire
  Ball, blunt weapons against undead), vendors refuse quest items with the game's own
  message, the character screen shows auras, curses and potions, and item level
  requirements match the original.

## v0.0.9 (2026-11-02)

- Couch co-op is now D2Decomp's own, built into the game: up to four controllers on one
  screen, each with their own hero and save. It replaces this project's earlier preview.
- How to start: connect the controllers before you start the game. Choose
  SINGLE PLAYER / COOP on the title screen. The first controller is player 1 and picks a
  hero as usual; every other controller presses **A** to choose its own hero (or make a
  new one) and shows "ready". When player 1 starts, everyone joins. A controller that
  connects later joins mid-game with its own list of heroes.
- On a Steam Deck, co-op uses external controllers (docked, or paired by Bluetooth). The
  Deck's own buttons still play single player handheld; they don't take a co-op seat.
- Every player has their own inventory, stash, merchants, skill tree and character
  screen, with their own coloured cursor (red, green, blue, magenta). One of these screens
  is open at a time; while one player is in theirs, the others keep playing.
- Heroes who join must match player 1's difficulty and their hardcore and expansion
  settings, as in Diablo II's own multiplayer.
- One camera keeps the party together. Waypoints, portals and stairs take everyone along.
  The party's life and mana are shown down the left edge of the screen.
- A hero who dies becomes a ghost and follows the party. Anyone can bring them back with
  the new **Resurrect** skill on their body, and reaching town revives them too. Your gear
  stays on you, so there is no corpse run.
- Act V, from D2Decomp: Harrogath, everything from the Bloody Foothills to the Worldstone
  Chamber, all six quests and Baal.
- Changed: mouse and keyboard no longer play next to the controllers as an extra hero.
  In co-op every hero has a controller. The `pad_player1` setting is gone.
- Your heroes and settings stay where they were.

## v0.0.8 (2026-11-02)

- Diablo 2 Couch now comes through the Warpzone launcher for Linux, the Steam Deck and
  Windows: it installs the game, finds your Diablo II folder, keeps the game up to date
  and shows these notes after each update.
- Everything from the earlier previews is in: up to four heroes on one screen (keyboard
  plus three controllers, or four controllers), one camera that keeps the party together,
  Acts I to IV with quests, waypoints and boss kills counting for every hero's save.
- An older Diablo II folder works without patching it yourself, as long as
  LODPatch_114d.exe lies in it: the game reads the 1.14d data straight from the patch.
- If the game ever closes unexpectedly, the next start sends one anonymous line (version,
  system, "crash") to Warpzone so it can be fixed. Turn it off with `fault_reports = 0`
  in d2d.cfg.

## v0.0.7 (2026-10-19)

- Player 1 on a controller (`pad_player1`, on by default on a Steam Deck) now uses
  D2Decomp's new gamepad layout: inventory, character, skill tree, quest log, automap and
  the menus open from the pad, with a cursor on the stick while a screen is open. Guests'
  controllers play as before.
- From D2Decomp: an optional widescreen view (launcher checkbox, or `widescreen = 1`); the
  party may spread across the wider view. Act IV closer to the original (seals, Hellforge,
  Diablo), Nightmare and Hell populated like the original, and monsters keep acting while
  a hero lies dead.

## v0.0.6 (2026-10-17)

- Act IV, from D2Decomp: the Pandemonium Fortress, the Outer Steppes, the Plains of
  Despair, the City of the Damned, the River of Flame and the Chaos Sanctuary with Izual,
  the Hellforge and Diablo.
- Act IV together: the hellgate takes the whole party to the fortress, whoever steps in;
  the Hellforge, the seals and Tyrael's portal work as player 1's when a guest uses them,
  and Hephasto's hammer goes into player 1's pack.
- Diablo's death and the Act IV waypoints count for every guest's save. A boss a guest
  kills with their own blow (Mephisto, the seal guardians, Diablo) now counts for the
  whole party, not only for that guest.
- Upstream's own crash reporting (Sentry) is switched off in our builds; our anonymous
  one-line crash report stays.

## v0.0.5 (2026-10-17)

- Linux: the tarball now runs on any Linux from the last years (glibc 2.28 or newer:
  Linux Mint, Ubuntu, Debian, Fedora, Arch, SteamOS) instead of only on the newest
  distributions. Unpack it and start `d2d-launcher`.

## v0.0.4 (2026-10-16)

- Act III together: quest items a guest picks up (Khalim's eye, heart and brain, the jade
  figurine, the Gidbinn, Lam Esen's tome, and in earlier acts the Cube and the staff
  pieces) go into player 1's pack, who talks to the NPCs and uses the Cube — so no quest
  gets stuck in a guest's pockets.
- Quest objects a guest uses (Khalim's chests, Lam Esen's stand, the sewer lever, the
  Gidbinn's altar, the compelling orb, the Arcane Sanctuary's portal) work as player 1's.
- Mephisto's death and the act reached count for every guest's save, like Andariel and
  Duriel.

## v0.0.3 (2026-10-16)

- Act II together: the Arcane Sanctuary's teleport pads take the whole party along
  instead of the camera pulling the player back.
- Guests keep what the party achieved in their own saves: Andariel and Duriel beaten,
  Acts II and III opened, the waypoints found together, and the act the party is in —
  so next time their hero starts in Lut Gholein, alone or as player 1.

## v0.0.2 (2026-10-16)

- Up to four heroes on one screen: the keyboard player and three gamepads, or four
  gamepads with `pad_player1`.
- The launcher tells you when a newer Diablo 2 Couch release is out (not in installs
  that Warpzone manages) and shows this list once after an update.
- `d2d --data <dir>` is remembered, so later starts find the game data without it.
- Installed through the Warpzone launcher, the game uses the Diablo II folder the
  launcher found (`WARPZONE_DATA_D2LOD`) without asking.
- Anonymous crash reports: if the game did not close normally, the next start sends
  one line (version, platform, "crash") so the bug can be fixed. Nothing else is sent.
  Turn it off with `fault_reports = 0` in d2d.cfg or `D2COUCH_NO_REPORT=1`.

## v0.0.1 (2026-10-16)

- First couch co-op preview: a second gamepad joins the game with its own saved hero,
  one shared camera keeps everyone on screen, Act I with upstream's Acts II and III.

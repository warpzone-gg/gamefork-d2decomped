# Diablo 2 Couch: the fork's own text (apps/d2d/couch_wz.cpp, lobby.cpp).
# The game's own text comes from the player's MPQs and is not translated here.
# Every catalog has the same keys and placeholders (scripts/couch-i18n.py checks).

## Players and accounts
player-seat = Player { $seat }
player-default = Player
guest = Guest
account-rename = { $name } (rename)
lobby-chosen = Player { $seat }: { $hero }
lobby-choosing = choosing
lobby-ready = ready, change
lobby-join = to join
typing-name = Name: { $text }
typing-code = Code: { $text }
typing-new-account = New account: { $text }
typing-link-code = Link code: { $text }

## Cloud saves and notices
cloud-save-title = { $player }'s cloud save
cloud-newer = { $hero } is newer in { $player }'s cloud saves than on this machine. Use the cloud's?
cloud-upload = Upload { $hero }'s progress to { $player }'s cloud saves?
link-code-title = Link code
link-code-failed = That link code did not work: { $error }
new-account-title = New account
new-account-failed = That name did not work: { $error }
switch-game-title = Switch game
switch-failed = Could not start { $game }: { $error }
hint-ok = OK
hint-use-cloud = Use the cloud's
hint-always-newest = Always the newest
hint-keep-this = Keep this one
hint-upload = Upload
hint-always = Always
hint-not-now = Not now

## Achievements and lost controllers
achievement-toast = Player { $seat } - achievement
pad-lost = Player { $seat }'s controller disconnected - waiting for it

## The warp menu
menu-warp = Warp
menu-players = Players
menu-game-mode = Game mode
menu-switch-game = Switch game
menu-summary = { $act } - { $difficulty } - { $players ->
    [one] { $players } player
   *[other] { $players } players
}
menu-change-mode = Change mode
mode-difficulty = Difficulty - the game is saved and starts again on it
mode-game-menu = Game menu (options, save and exit)
mode-view = View - F switches it in the game too
mode-view-shared = Shared: one screen, the party together
mode-view-split = Split: each player their own view
mode-playing = { $difficulty }  (playing)
mode-locked = { $difficulty }  (locked)
hint-choose = Choose
hint-back = Back
hint-warp-there = Warp there
hint-player = Player
hint-account = Account
hint-leave = Leave
hint-to-join = to join
switch-looking = Looking for games every player can play...
switch-none = No other game that every player can play is installed.
switch-installs-first = { $game }  (installs first)
tile-choosing-hero = choosing a hero
tile-level = Level { $level } { $class }
tile-controller-lost = controller lost
tile-playing = playing

## Difficulties, acts and classes
difficulty-normal = Normal
difficulty-nightmare = Nightmare
difficulty-hell = Hell
act-1 = Act I
act-2 = Act II
act-3 = Act III
act-4 = Act IV
act-5 = Act V
class-amazon = Amazon
class-sorceress = Sorceress
class-necromancer = Necromancer
class-paladin = Paladin
class-barbarian = Barbarian
class-druid = Druid
class-assassin = Assassin

## Achievements (also the descriptor's [[achievements]] names and descriptions)
ach-first-quest = First Errand
ach-first-quest-desc = Complete the first quest of Act I.
ach-act1-normal = Act I Cleared
ach-act1-normal-desc = Defeat the last boss of Act I on Normal.
ach-act2-normal = Act II Cleared
ach-act2-normal-desc = Defeat the last boss of Act II on Normal.
ach-act3-normal = Act III Cleared
ach-act3-normal-desc = Defeat the last boss of Act III on Normal.
ach-act4-normal = Act IV Cleared
ach-act4-normal-desc = Defeat the last boss of Act IV on Normal.
ach-act5-normal = Normal Conquered
ach-act5-normal-desc = Defeat the last boss of Act V on Normal.
ach-act1-nightmare = Act I Cleared: Nightmare
ach-act1-nightmare-desc = Defeat the last boss of Act I on Nightmare.
ach-act2-nightmare = Act II Cleared: Nightmare
ach-act2-nightmare-desc = Defeat the last boss of Act II on Nightmare.
ach-act3-nightmare = Act III Cleared: Nightmare
ach-act3-nightmare-desc = Defeat the last boss of Act III on Nightmare.
ach-act4-nightmare = Act IV Cleared: Nightmare
ach-act4-nightmare-desc = Defeat the last boss of Act IV on Nightmare.
ach-act5-nightmare = Nightmare Conquered
ach-act5-nightmare-desc = Defeat the last boss of Act V on Nightmare.
ach-act1-hell = Act I Cleared: Hell
ach-act1-hell-desc = Defeat the last boss of Act I on Hell.
ach-act2-hell = Act II Cleared: Hell
ach-act2-hell-desc = Defeat the last boss of Act II on Hell.
ach-act3-hell = Act III Cleared: Hell
ach-act3-hell-desc = Defeat the last boss of Act III on Hell.
ach-act4-hell = Act IV Cleared: Hell
ach-act4-hell-desc = Defeat the last boss of Act IV on Hell.
ach-act5-hell = Hell Conquered
ach-act5-hell-desc = Defeat the last boss of Act V on Hell.
ach-level-10 = Finding Your Feet
ach-level-10-desc = Reach character level 10.
ach-level-25 = Seasoned
ach-level-25-desc = Reach character level 25.
ach-level-50 = Veteran
ach-level-50-desc = Reach character level 50.
ach-level-75 = Champion
ach-level-75-desc = Reach character level 75.
ach-level-99 = Ninety-Nine
ach-level-99-desc = Reach character level 99.
ach-side-by-side = Side by Side
ach-side-by-side-desc = Defeat an act's last boss with at least one other hero in the game.
ach-full-couch = Full Couch
ach-full-couch-desc = Defeat an act's last boss with four heroes in the game.

# Online co-op through a Warpzone room (couch_online.cpp)
online-connecting = Online: connecting to Warpzone...
online-hosting = Online room open: { $players } joined
online-hosting-code = Online room { $code }: { $players } joined
online-hosting-friends = Online room for friends: { $players } joined
online-waiting = Online: waiting for the room's host...
online-joined = Online in { $host }'s room
online-joined-relayed = Online in { $host }'s room (relayed)
online-watching = Watching { $host }'s game
online-watchers = { $count ->
    [one] 1 watching
   *[other] { $count } watching
}
online-failed = Online play failed: { $reason }
online-closed = Online: the host's room has closed

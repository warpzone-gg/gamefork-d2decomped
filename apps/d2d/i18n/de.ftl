# Diablo 2 Couch: der eigene Text des Forks (siehe en.ftl).

## Players and accounts
player-seat = Spieler { $seat }
player-default = Spieler
guest = Gast
account-rename = { $name } (umbenennen)
lobby-chosen = Spieler { $seat }: { $hero }
lobby-choosing = wählt
lobby-ready = bereit, ändern
lobby-join = zum Beitreten
typing-name = Name: { $text }
typing-code = Code: { $text }
typing-new-account = Neues Konto: { $text }
typing-link-code = Verknüpfungscode: { $text }

## Cloud saves and notices
cloud-save-title = Cloud-Spielstand von { $player }
cloud-newer = { $hero } ist in den Cloud-Spielständen von { $player } neuer als auf diesem Gerät. Den aus der Cloud nehmen?
cloud-upload = Den Fortschritt von { $hero } in die Cloud-Spielstände von { $player } hochladen?
link-code-title = Verknüpfungscode
link-code-failed = Dieser Verknüpfungscode hat nicht funktioniert: { $error }
new-account-title = Neues Konto
new-account-failed = Dieser Name hat nicht funktioniert: { $error }
switch-game-title = Spiel wechseln
switch-failed = { $game } konnte nicht gestartet werden: { $error }
hint-ok = OK
hint-use-cloud = Den aus der Cloud
hint-always-newest = Immer den neuesten
hint-keep-this = Diesen behalten
hint-upload = Hochladen
hint-always = Immer
hint-not-now = Nicht jetzt

## Achievements and lost controllers
achievement-toast = Spieler { $seat } - Erfolg
pad-lost = Controller von Spieler { $seat } getrennt - warte darauf

## The warp menu
menu-warp = Warp
menu-players = Spieler
menu-game-mode = Spielmodus
menu-switch-game = Spiel wechseln
menu-summary = { $act } - { $difficulty } - { $players ->
    [one] { $players } Spieler
   *[other] { $players } Spieler
}
menu-change-mode = Modus ändern
mode-difficulty = Schwierigkeit - das Spiel wird gespeichert und darauf neu gestartet
mode-game-menu = Spielmenü (Optionen, Speichern und Beenden)
mode-view = Ansicht - F wechselt sie auch im Spiel
mode-view-shared = Gemeinsam: ein Bild, die Gruppe zusammen
mode-view-split = Geteilt: jeder Spieler mit eigener Ansicht
mode-playing = { $difficulty }  (läuft)
mode-locked = { $difficulty }  (gesperrt)
hint-choose = Wählen
hint-back = Zurück
hint-warp-there = Dorthin warpen
hint-player = Spieler
hint-account = Konto
hint-leave = Verlassen
hint-to-join = zum Beitreten
switch-looking = Suche Spiele, die alle Spieler spielen können...
switch-none = Kein anderes Spiel installiert, das alle Spieler spielen können.
switch-installs-first = { $game }  (wird zuerst installiert)
tile-choosing-hero = wählt einen Helden
tile-level = Stufe { $level } { $class }
tile-controller-lost = Controller getrennt
tile-playing = spielt

## Difficulties, acts and classes
difficulty-normal = Normal
difficulty-nightmare = Albtraum
difficulty-hell = Hölle
act-1 = Akt I
act-2 = Akt II
act-3 = Akt III
act-4 = Akt IV
act-5 = Akt V
class-amazon = Amazone
class-sorceress = Zauberin
class-necromancer = Totenbeschwörer
class-paladin = Paladin
class-barbarian = Barbar
class-druid = Druide
class-assassin = Assassine

## Achievements
ach-first-quest = Erster Auftrag
ach-first-quest-desc = Schließe den ersten Auftrag von Akt I ab.
ach-act1-normal = Akt I geschafft
ach-act1-normal-desc = Besiege den letzten Boss von Akt I auf Normal.
ach-act2-normal = Akt II geschafft
ach-act2-normal-desc = Besiege den letzten Boss von Akt II auf Normal.
ach-act3-normal = Akt III geschafft
ach-act3-normal-desc = Besiege den letzten Boss von Akt III auf Normal.
ach-act4-normal = Akt IV geschafft
ach-act4-normal-desc = Besiege den letzten Boss von Akt IV auf Normal.
ach-act5-normal = Normal bezwungen
ach-act5-normal-desc = Besiege den letzten Boss von Akt V auf Normal.
ach-act1-nightmare = Akt I geschafft: Albtraum
ach-act1-nightmare-desc = Besiege den letzten Boss von Akt I auf Albtraum.
ach-act2-nightmare = Akt II geschafft: Albtraum
ach-act2-nightmare-desc = Besiege den letzten Boss von Akt II auf Albtraum.
ach-act3-nightmare = Akt III geschafft: Albtraum
ach-act3-nightmare-desc = Besiege den letzten Boss von Akt III auf Albtraum.
ach-act4-nightmare = Akt IV geschafft: Albtraum
ach-act4-nightmare-desc = Besiege den letzten Boss von Akt IV auf Albtraum.
ach-act5-nightmare = Albtraum bezwungen
ach-act5-nightmare-desc = Besiege den letzten Boss von Akt V auf Albtraum.
ach-act1-hell = Akt I geschafft: Hölle
ach-act1-hell-desc = Besiege den letzten Boss von Akt I auf Hölle.
ach-act2-hell = Akt II geschafft: Hölle
ach-act2-hell-desc = Besiege den letzten Boss von Akt II auf Hölle.
ach-act3-hell = Akt III geschafft: Hölle
ach-act3-hell-desc = Besiege den letzten Boss von Akt III auf Hölle.
ach-act4-hell = Akt IV geschafft: Hölle
ach-act4-hell-desc = Besiege den letzten Boss von Akt IV auf Hölle.
ach-act5-hell = Hölle bezwungen
ach-act5-hell-desc = Besiege den letzten Boss von Akt V auf Hölle.
ach-level-10 = Erste Schritte
ach-level-10-desc = Erreiche Charakterstufe 10.
ach-level-25 = Erfahren
ach-level-25-desc = Erreiche Charakterstufe 25.
ach-level-50 = Veteran
ach-level-50-desc = Erreiche Charakterstufe 50.
ach-level-75 = Champion
ach-level-75-desc = Erreiche Charakterstufe 75.
ach-level-99 = Neunundneunzig
ach-level-99-desc = Erreiche Charakterstufe 99.
ach-side-by-side = Seite an Seite
ach-side-by-side-desc = Besiege den letzten Boss eines Akts mit mindestens einem weiteren Helden im Spiel.
ach-full-couch = Volles Sofa
ach-full-couch-desc = Besiege den letzten Boss eines Akts mit vier Helden im Spiel.

# Online co-op through a Warpzone room (couch_online.cpp)
online-connecting = Online: Verbindung zu Warpzone...
online-hosting = Online-Raum offen: { $players } beigetreten
online-hosting-code = Online-Raum { $code }: { $players } beigetreten
online-hosting-friends = Online-Raum für Freunde: { $players } beigetreten
online-waiting = Online: warte auf den Gastgeber...
online-joined = Online im Raum von { $host }
online-joined-relayed = Online im Raum von { $host } (über Relay)
online-watching = Zuschauer im Spiel von { $host }
online-watchers = { $count ->
    [one] 1 schaut zu
   *[other] { $count } schauen zu
}
online-failed = Online-Spiel fehlgeschlagen: { $reason }
online-closed = Online: der Raum des Gastgebers ist geschlossen

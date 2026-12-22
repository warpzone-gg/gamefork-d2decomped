# Diablo 2 Couch : le texte propre au fork (voir en.ftl).

## Players and accounts
player-seat = Joueur { $seat }
player-default = Joueur
guest = Invité
account-rename = { $name } (renommer)
lobby-chosen = Joueur { $seat } : { $hero }
lobby-choosing = choisit
lobby-ready = prêt, changer
lobby-join = pour rejoindre
typing-name = Nom : { $text }
typing-code = Code : { $text }
typing-new-account = Nouveau compte : { $text }
typing-link-code = Code de liaison : { $text }

## Cloud saves and notices
cloud-save-title = Sauvegarde cloud de { $player }
cloud-newer = { $hero } est plus récent dans les sauvegardes cloud de { $player } que sur cette machine. Utiliser celle du cloud ?
cloud-upload = Envoyer la progression de { $hero } dans les sauvegardes cloud de { $player } ?
link-code-title = Code de liaison
link-code-failed = Ce code de liaison n'a pas fonctionné : { $error }
new-account-title = Nouveau compte
new-account-failed = Ce nom n'a pas fonctionné : { $error }
switch-game-title = Changer de jeu
switch-failed = Impossible de lancer { $game } : { $error }
hint-ok = OK
hint-use-cloud = Celle du cloud
hint-always-newest = Toujours la plus récente
hint-keep-this = Garder celle-ci
hint-upload = Envoyer
hint-always = Toujours
hint-not-now = Pas maintenant

## Achievements and lost controllers
achievement-toast = Joueur { $seat } - succès
pad-lost = Manette du joueur { $seat } déconnectée - en attente

## The warp menu
menu-warp = Warp
menu-players = Joueurs
menu-game-mode = Mode de jeu
menu-switch-game = Changer de jeu
menu-summary = { $act } - { $difficulty } - { $players ->
    [one] { $players } joueur
   *[other] { $players } joueurs
}
menu-change-mode = Changer de mode
mode-difficulty = Difficulté - la partie est sauvegardée et relancée dans ce mode
mode-game-menu = Menu du jeu (options, sauvegarder et quitter)
mode-view = Vue - F la change aussi en jeu
mode-view-shared = Partagée : un écran, le groupe ensemble
mode-view-split = Divisée : chaque joueur sa propre vue
mode-playing = { $difficulty }  (en cours)
mode-locked = { $difficulty }  (verrouillé)
hint-choose = Choisir
hint-back = Retour
hint-warp-there = Y aller
hint-player = Joueur
hint-account = Compte
hint-leave = Quitter
hint-to-join = pour rejoindre
switch-looking = Recherche de jeux jouables par tous les joueurs...
switch-none = Aucun autre jeu jouable par tous les joueurs n'est installé.
switch-installs-first = { $game }  (installation d'abord)
tile-choosing-hero = choisit un héros
tile-level = Niveau { $level } { $class }
tile-controller-lost = manette perdue
tile-playing = joue

## Difficulties, acts and classes
difficulty-normal = Normal
difficulty-nightmare = Cauchemar
difficulty-hell = Enfer
act-1 = Acte I
act-2 = Acte II
act-3 = Acte III
act-4 = Acte IV
act-5 = Acte V
class-amazon = Amazone
class-sorceress = Ensorceleuse
class-necromancer = Nécromancien
class-paladin = Paladin
class-barbarian = Barbare
class-druid = Druide
class-assassin = Assassine

## Achievements
ach-first-quest = Première mission
ach-first-quest-desc = Accomplis la première quête de l'acte I.
ach-act1-normal = Acte I terminé
ach-act1-normal-desc = Vaincs le dernier boss de l'acte I en Normal.
ach-act2-normal = Acte II terminé
ach-act2-normal-desc = Vaincs le dernier boss de l'acte II en Normal.
ach-act3-normal = Acte III terminé
ach-act3-normal-desc = Vaincs le dernier boss de l'acte III en Normal.
ach-act4-normal = Acte IV terminé
ach-act4-normal-desc = Vaincs le dernier boss de l'acte IV en Normal.
ach-act5-normal = Normal conquis
ach-act5-normal-desc = Vaincs le dernier boss de l'acte V en Normal.
ach-act1-nightmare = Acte I terminé : Cauchemar
ach-act1-nightmare-desc = Vaincs le dernier boss de l'acte I en Cauchemar.
ach-act2-nightmare = Acte II terminé : Cauchemar
ach-act2-nightmare-desc = Vaincs le dernier boss de l'acte II en Cauchemar.
ach-act3-nightmare = Acte III terminé : Cauchemar
ach-act3-nightmare-desc = Vaincs le dernier boss de l'acte III en Cauchemar.
ach-act4-nightmare = Acte IV terminé : Cauchemar
ach-act4-nightmare-desc = Vaincs le dernier boss de l'acte IV en Cauchemar.
ach-act5-nightmare = Cauchemar conquis
ach-act5-nightmare-desc = Vaincs le dernier boss de l'acte V en Cauchemar.
ach-act1-hell = Acte I terminé : Enfer
ach-act1-hell-desc = Vaincs le dernier boss de l'acte I en Enfer.
ach-act2-hell = Acte II terminé : Enfer
ach-act2-hell-desc = Vaincs le dernier boss de l'acte II en Enfer.
ach-act3-hell = Acte III terminé : Enfer
ach-act3-hell-desc = Vaincs le dernier boss de l'acte III en Enfer.
ach-act4-hell = Acte IV terminé : Enfer
ach-act4-hell-desc = Vaincs le dernier boss de l'acte IV en Enfer.
ach-act5-hell = Enfer conquis
ach-act5-hell-desc = Vaincs le dernier boss de l'acte V en Enfer.
ach-level-10 = Premiers pas
ach-level-10-desc = Atteins le niveau 10.
ach-level-25 = Aguerri
ach-level-25-desc = Atteins le niveau 25.
ach-level-50 = Vétéran
ach-level-50-desc = Atteins le niveau 50.
ach-level-75 = Champion
ach-level-75-desc = Atteins le niveau 75.
ach-level-99 = Quatre-vingt-dix-neuf
ach-level-99-desc = Atteins le niveau 99.
ach-side-by-side = Côte à côte
ach-side-by-side-desc = Vaincs le dernier boss d'un acte avec au moins un autre héros dans la partie.
ach-full-couch = Canapé complet
ach-full-couch-desc = Vaincs le dernier boss d'un acte avec quatre héros dans la partie.

# Online co-op through a Warpzone room (couch_online.cpp)
online-connecting = En ligne : connexion à Warpzone...
online-hosting = Salon en ligne ouvert : { $players } connecté(s)
online-hosting-code = Salon en ligne { $code } : { $players } connecté(s)
online-hosting-friends = Salon en ligne entre amis : { $players } connecté(s)
online-waiting = En ligne : en attente de l'hôte...
online-joined = En ligne dans le salon de { $host }
online-joined-relayed = En ligne dans le salon de { $host } (relayé)
online-watching = Spectateur de la partie de { $host }
online-watchers = { $count ->
    [one] 1 spectateur
   *[other] { $count } spectateurs
}
online-failed = Échec du jeu en ligne : { $reason }
online-closed = En ligne : le salon de l'hôte est fermé

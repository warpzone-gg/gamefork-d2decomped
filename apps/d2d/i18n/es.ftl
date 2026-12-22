# Diablo 2 Couch: el texto propio del fork (ver en.ftl).

## Players and accounts
player-seat = Jugador { $seat }
player-default = Jugador
guest = Invitado
account-rename = { $name } (renombrar)
lobby-chosen = Jugador { $seat }: { $hero }
lobby-choosing = eligiendo
lobby-ready = listo, cambiar
lobby-join = para unirse
typing-name = Nombre: { $text }
typing-code = Código: { $text }
typing-new-account = Cuenta nueva: { $text }
typing-link-code = Código de vínculo: { $text }

## Cloud saves and notices
cloud-save-title = Partida en la nube de { $player }
cloud-newer = { $hero } es más reciente en las partidas en la nube de { $player } que en este equipo. ¿Usar la de la nube?
cloud-upload = ¿Subir el progreso de { $hero } a las partidas en la nube de { $player }?
link-code-title = Código de vínculo
link-code-failed = Ese código de vínculo no funcionó: { $error }
new-account-title = Cuenta nueva
new-account-failed = Ese nombre no funcionó: { $error }
switch-game-title = Cambiar de juego
switch-failed = No se pudo iniciar { $game }: { $error }
hint-ok = Aceptar
hint-use-cloud = La de la nube
hint-always-newest = Siempre la más reciente
hint-keep-this = Conservar esta
hint-upload = Subir
hint-always = Siempre
hint-not-now = Ahora no

## Achievements and lost controllers
achievement-toast = Jugador { $seat } - logro
pad-lost = Mando del jugador { $seat } desconectado - esperándolo

## The warp menu
menu-warp = Warp
menu-players = Jugadores
menu-game-mode = Modo de juego
menu-switch-game = Cambiar de juego
menu-summary = { $act } - { $difficulty } - { $players ->
    [one] { $players } jugador
   *[other] { $players } jugadores
}
menu-change-mode = Cambiar modo
mode-difficulty = Dificultad - la partida se guarda y empieza de nuevo en ella
mode-game-menu = Menú del juego (opciones, guardar y salir)
mode-view = Vista - F también la cambia en el juego
mode-view-shared = Compartida: una pantalla, el grupo junto
mode-view-split = Dividida: cada jugador con su propia vista
mode-playing = { $difficulty }  (en juego)
mode-locked = { $difficulty }  (bloqueada)
hint-choose = Elegir
hint-back = Volver
hint-warp-there = Ir allí
hint-player = Jugador
hint-account = Cuenta
hint-leave = Salir
hint-to-join = para unirse
switch-looking = Buscando juegos que todos los jugadores puedan jugar...
switch-none = No hay instalado otro juego que todos los jugadores puedan jugar.
switch-installs-first = { $game }  (se instala primero)
tile-choosing-hero = eligiendo un héroe
tile-level = Nivel { $level } { $class }
tile-controller-lost = mando perdido
tile-playing = jugando

## Difficulties, acts and classes
difficulty-normal = Normal
difficulty-nightmare = Pesadilla
difficulty-hell = Infierno
act-1 = Acto I
act-2 = Acto II
act-3 = Acto III
act-4 = Acto IV
act-5 = Acto V
class-amazon = Amazona
class-sorceress = Hechicera
class-necromancer = Nigromante
class-paladin = Paladín
class-barbarian = Bárbaro
class-druid = Druida
class-assassin = Asesina

## Achievements
ach-first-quest = Primer encargo
ach-first-quest-desc = Completa la primera misión del acto I.
ach-act1-normal = Acto I superado
ach-act1-normal-desc = Derrota al último jefe del acto I en Normal.
ach-act2-normal = Acto II superado
ach-act2-normal-desc = Derrota al último jefe del acto II en Normal.
ach-act3-normal = Acto III superado
ach-act3-normal-desc = Derrota al último jefe del acto III en Normal.
ach-act4-normal = Acto IV superado
ach-act4-normal-desc = Derrota al último jefe del acto IV en Normal.
ach-act5-normal = Normal conquistado
ach-act5-normal-desc = Derrota al último jefe del acto V en Normal.
ach-act1-nightmare = Acto I superado: Pesadilla
ach-act1-nightmare-desc = Derrota al último jefe del acto I en Pesadilla.
ach-act2-nightmare = Acto II superado: Pesadilla
ach-act2-nightmare-desc = Derrota al último jefe del acto II en Pesadilla.
ach-act3-nightmare = Acto III superado: Pesadilla
ach-act3-nightmare-desc = Derrota al último jefe del acto III en Pesadilla.
ach-act4-nightmare = Acto IV superado: Pesadilla
ach-act4-nightmare-desc = Derrota al último jefe del acto IV en Pesadilla.
ach-act5-nightmare = Pesadilla conquistada
ach-act5-nightmare-desc = Derrota al último jefe del acto V en Pesadilla.
ach-act1-hell = Acto I superado: Infierno
ach-act1-hell-desc = Derrota al último jefe del acto I en Infierno.
ach-act2-hell = Acto II superado: Infierno
ach-act2-hell-desc = Derrota al último jefe del acto II en Infierno.
ach-act3-hell = Acto III superado: Infierno
ach-act3-hell-desc = Derrota al último jefe del acto III en Infierno.
ach-act4-hell = Acto IV superado: Infierno
ach-act4-hell-desc = Derrota al último jefe del acto IV en Infierno.
ach-act5-hell = Infierno conquistado
ach-act5-hell-desc = Derrota al último jefe del acto V en Infierno.
ach-level-10 = Primeros pasos
ach-level-10-desc = Alcanza el nivel 10.
ach-level-25 = Curtido
ach-level-25-desc = Alcanza el nivel 25.
ach-level-50 = Veterano
ach-level-50-desc = Alcanza el nivel 50.
ach-level-75 = Campeón
ach-level-75-desc = Alcanza el nivel 75.
ach-level-99 = Noventa y nueve
ach-level-99-desc = Alcanza el nivel 99.
ach-side-by-side = Codo con codo
ach-side-by-side-desc = Derrota al último jefe de un acto con al menos otro héroe en la partida.
ach-full-couch = Sofá completo
ach-full-couch-desc = Derrota al último jefe de un acto con cuatro héroes en la partida.

# Online co-op through a Warpzone room (couch_online.cpp)
online-connecting = En línea: conectando con Warpzone...
online-hosting = Sala en línea abierta: { $players } unidos
online-hosting-code = Sala en línea { $code }: { $players } unidos
online-hosting-friends = Sala en línea para amigos: { $players } unidos
online-waiting = En línea: esperando al anfitrión...
online-joined = En línea en la sala de { $host }
online-joined-relayed = En línea en la sala de { $host } (por relé)
online-watching = Viendo la partida de { $host }
online-watchers = { $count ->
    [one] 1 espectador
   *[other] { $count } espectadores
}
online-failed = Falló el juego en línea: { $reason }
online-closed = En línea: la sala del anfitrión se ha cerrado

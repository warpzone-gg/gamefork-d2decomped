# Diablo 2 Couch: собственный текст форка (см. en.ftl).

## Players and accounts
player-seat = Игрок { $seat }
player-default = Игрок
guest = Гость
account-rename = { $name } (переименовать)
lobby-chosen = Игрок { $seat }: { $hero }
lobby-choosing = выбирает
lobby-ready = готов, изменить
lobby-join = присоединиться
typing-name = Имя: { $text }
typing-code = Код: { $text }
typing-new-account = Новая учётная запись: { $text }
typing-link-code = Код привязки: { $text }

## Cloud saves and notices
cloud-save-title = Облачное сохранение: { $player }
cloud-newer = { $hero } в облачных сохранениях игрока { $player } новее, чем на этом устройстве. Взять из облака?
cloud-upload = Загрузить прогресс { $hero } в облачные сохранения игрока { $player }?
link-code-title = Код привязки
link-code-failed = Этот код привязки не подошёл: { $error }
new-account-title = Новая учётная запись
new-account-failed = Это имя не подошло: { $error }
switch-game-title = Сменить игру
switch-failed = Не удалось запустить { $game }: { $error }
hint-ok = ОК
hint-use-cloud = Из облака
hint-always-newest = Всегда новейшее
hint-keep-this = Оставить это
hint-upload = Загрузить
hint-always = Всегда
hint-not-now = Не сейчас

## Achievements and lost controllers
achievement-toast = Игрок { $seat } - достижение
pad-lost = Геймпад игрока { $seat } отключён - ожидание

## The warp menu
menu-warp = Варп
menu-players = Игроки
menu-game-mode = Режим игры
menu-switch-game = Сменить игру
menu-summary = { $act } - { $difficulty } - { $players ->
    [one] { $players } игрок
    [few] { $players } игрока
    [many] { $players } игроков
   *[other] { $players } игрока
}
menu-change-mode = Сменить режим
mode-difficulty = Сложность - игра сохраняется и начинается заново на ней
mode-game-menu = Меню игры (настройки, сохранить и выйти)
mode-view = Вид - в игре его переключает F
mode-view-shared = Общий: один экран, отряд вместе
mode-view-split = Раздельный: у каждого игрока свой вид
mode-playing = { $difficulty }  (идёт)
mode-locked = { $difficulty }  (закрыто)
hint-choose = Выбрать
hint-back = Назад
hint-warp-there = Перейти туда
hint-player = Игрок
hint-account = Учётная запись
hint-leave = Выйти
hint-to-join = присоединиться
switch-looking = Ищем игры, доступные всем игрокам...
switch-none = Другой игры, доступной всем игрокам, не установлено.
switch-installs-first = { $game }  (сначала установка)
tile-choosing-hero = выбирает героя
tile-level = { $class }, ур. { $level }
tile-controller-lost = геймпад потерян
tile-playing = играет

## Difficulties, acts and classes
difficulty-normal = Обычный
difficulty-nightmare = Кошмар
difficulty-hell = Ад
act-1 = Акт I
act-2 = Акт II
act-3 = Акт III
act-4 = Акт IV
act-5 = Акт V
class-amazon = Амазонка
class-sorceress = Волшебница
class-necromancer = Некромант
class-paladin = Паладин
class-barbarian = Варвар
class-druid = Друид
class-assassin = Ассасин

## Achievements
ach-first-quest = Первое поручение
ach-first-quest-desc = Выполните первое задание акта I.
ach-act1-normal = Акт I пройден
ach-act1-normal-desc = Победите последнего босса акта I на обычной сложности.
ach-act2-normal = Акт II пройден
ach-act2-normal-desc = Победите последнего босса акта II на обычной сложности.
ach-act3-normal = Акт III пройден
ach-act3-normal-desc = Победите последнего босса акта III на обычной сложности.
ach-act4-normal = Акт IV пройден
ach-act4-normal-desc = Победите последнего босса акта IV на обычной сложности.
ach-act5-normal = Обычный покорён
ach-act5-normal-desc = Победите последнего босса акта V на обычной сложности.
ach-act1-nightmare = Акт I пройден: Кошмар
ach-act1-nightmare-desc = Победите последнего босса акта I на сложности «Кошмар».
ach-act2-nightmare = Акт II пройден: Кошмар
ach-act2-nightmare-desc = Победите последнего босса акта II на сложности «Кошмар».
ach-act3-nightmare = Акт III пройден: Кошмар
ach-act3-nightmare-desc = Победите последнего босса акта III на сложности «Кошмар».
ach-act4-nightmare = Акт IV пройден: Кошмар
ach-act4-nightmare-desc = Победите последнего босса акта IV на сложности «Кошмар».
ach-act5-nightmare = Кошмар покорён
ach-act5-nightmare-desc = Победите последнего босса акта V на сложности «Кошмар».
ach-act1-hell = Акт I пройден: Ад
ach-act1-hell-desc = Победите последнего босса акта I на сложности «Ад».
ach-act2-hell = Акт II пройден: Ад
ach-act2-hell-desc = Победите последнего босса акта II на сложности «Ад».
ach-act3-hell = Акт III пройден: Ад
ach-act3-hell-desc = Победите последнего босса акта III на сложности «Ад».
ach-act4-hell = Акт IV пройден: Ад
ach-act4-hell-desc = Победите последнего босса акта IV на сложности «Ад».
ach-act5-hell = Ад покорён
ach-act5-hell-desc = Победите последнего босса акта V на сложности «Ад».
ach-level-10 = Первые шаги
ach-level-10-desc = Достигните 10-го уровня персонажа.
ach-level-25 = Бывалый
ach-level-25-desc = Достигните 25-го уровня персонажа.
ach-level-50 = Ветеран
ach-level-50-desc = Достигните 50-го уровня персонажа.
ach-level-75 = Чемпион
ach-level-75-desc = Достигните 75-го уровня персонажа.
ach-level-99 = Девяносто девять
ach-level-99-desc = Достигните 99-го уровня персонажа.
ach-side-by-side = Плечом к плечу
ach-side-by-side-desc = Победите последнего босса акта, когда в игре есть хотя бы ещё один герой.
ach-full-couch = Полный диван
ach-full-couch-desc = Победите последнего босса акта, когда в игре четыре героя.

# Online co-op through a Warpzone room (couch_online.cpp)
online-connecting = Онлайн: подключение к Warpzone…
online-hosting = Онлайн-комната открыта: присоединились { $players }
online-hosting-code = Онлайн-комната { $code }: присоединились { $players }
online-hosting-friends = Онлайн-комната для друзей: присоединились { $players }
online-waiting = Онлайн: ожидание хозяина комнаты…
online-joined = Онлайн в комнате { $host }
online-joined-relayed = Онлайн в комнате { $host } (через ретранслятор)
online-watching = Вы зритель игры { $host }
online-watchers = Зрителей: { $count }
online-failed = Сбой онлайн-игры: { $reason }
online-closed = Онлайн: комната хозяина закрыта

// SPDX-License-Identifier: GPL-3.0-or-later
// Diablo 2 Couch (fork only): the Warpzone kit achievements, what earns them.
//
// Each seat earns them on its own Warpzone account, offline too
// (apps/d2d/couch_wz.cpp unlocks them; libwarpzone journals and sends them).
// The ids, names and descriptions here are the descriptor's [[achievements]]
// (packaging/warpzone/diablo2-couch.toml); test_couch_achievements keeps the
// two in step. Our own names, no game art.
//
// What counts, read from a hero's live state (the d2s quest block, which the
// World writes as quests progress, and its level stat):
//   - an act's last boss down on a difficulty: that act's last quest done
//     (bit 0), or the kill's own bit before the reward: Act I's bit 1 (reward
//     due, set at the kill for those nearby), Act II's bit 5 (at Duriel's
//     death in his lair). Acts III-V set bit 0 at the kill itself
//     (components/rules/quests*.hpp);
//   - the first quest of Act I done on any difficulty (bit 0 or 1);
//   - character level 10/25/50/75/99;
//   - group: an act's last boss went down in this game for a hero while at
//     least two (four) heroes were in it — those heroes earn it.
#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

namespace d2d::couch::achievements {

using QuestBlock = std::array<std::uint8_t, 96>;

struct Hero {
    std::array<QuestBlock, 3> quests{};   // normal, nightmare, hell
    int level = 0;
};

enum class Scope { Player, Group };

struct Def {
    std::string_view id;
    Scope scope;
    int points;
    std::string_view name_en, description_en, name_de, description_de;
};

inline constexpr int kActs = 5, kDifficulties = 3;
inline constexpr std::array<int, kActs> kLastQuest{ 6, 14, 0x16, 0x1a, 0x28 };   // each act's last quest word
inline constexpr std::array<int, kActs> kKillBit{ 1, 5, 0, 0, 0 };               // set at the boss's death
inline constexpr std::array<int, 5> kLevels{ 10, 25, 50, 75, 99 };

// Every achievement, in the descriptor's order.
inline constexpr std::array<Def, 23> kAll{ {
    { "first-quest", Scope::Player, 5, "First Errand", "Complete the first quest of Act I.", "Erster Auftrag", "Schließe den ersten Auftrag von Akt I ab." },
    { "act1-normal", Scope::Player, 10, "Act I Cleared", "Defeat the last boss of Act I on Normal.", "Akt I geschafft", "Besiege den letzten Boss von Akt I auf Normal." },
    { "act2-normal", Scope::Player, 10, "Act II Cleared", "Defeat the last boss of Act II on Normal.", "Akt II geschafft", "Besiege den letzten Boss von Akt II auf Normal." },
    { "act3-normal", Scope::Player, 10, "Act III Cleared", "Defeat the last boss of Act III on Normal.", "Akt III geschafft", "Besiege den letzten Boss von Akt III auf Normal." },
    { "act4-normal", Scope::Player, 10, "Act IV Cleared", "Defeat the last boss of Act IV on Normal.", "Akt IV geschafft", "Besiege den letzten Boss von Akt IV auf Normal." },
    { "act5-normal", Scope::Player, 20, "Normal Conquered", "Defeat the last boss of Act V on Normal.", "Normal bezwungen", "Besiege den letzten Boss von Akt V auf Normal." },
    { "act1-nightmare", Scope::Player, 15, "Act I Cleared: Nightmare", "Defeat the last boss of Act I on Nightmare.", "Akt I geschafft: Albtraum", "Besiege den letzten Boss von Akt I auf Albtraum." },
    { "act2-nightmare", Scope::Player, 15, "Act II Cleared: Nightmare", "Defeat the last boss of Act II on Nightmare.", "Akt II geschafft: Albtraum", "Besiege den letzten Boss von Akt II auf Albtraum." },
    { "act3-nightmare", Scope::Player, 15, "Act III Cleared: Nightmare", "Defeat the last boss of Act III on Nightmare.", "Akt III geschafft: Albtraum", "Besiege den letzten Boss von Akt III auf Albtraum." },
    { "act4-nightmare", Scope::Player, 15, "Act IV Cleared: Nightmare", "Defeat the last boss of Act IV on Nightmare.", "Akt IV geschafft: Albtraum", "Besiege den letzten Boss von Akt IV auf Albtraum." },
    { "act5-nightmare", Scope::Player, 30, "Nightmare Conquered", "Defeat the last boss of Act V on Nightmare.", "Albtraum bezwungen", "Besiege den letzten Boss von Akt V auf Albtraum." },
    { "act1-hell", Scope::Player, 20, "Act I Cleared: Hell", "Defeat the last boss of Act I on Hell.", "Akt I geschafft: Hölle", "Besiege den letzten Boss von Akt I auf Hölle." },
    { "act2-hell", Scope::Player, 20, "Act II Cleared: Hell", "Defeat the last boss of Act II on Hell.", "Akt II geschafft: Hölle", "Besiege den letzten Boss von Akt II auf Hölle." },
    { "act3-hell", Scope::Player, 20, "Act III Cleared: Hell", "Defeat the last boss of Act III on Hell.", "Akt III geschafft: Hölle", "Besiege den letzten Boss von Akt III auf Hölle." },
    { "act4-hell", Scope::Player, 20, "Act IV Cleared: Hell", "Defeat the last boss of Act IV on Hell.", "Akt IV geschafft: Hölle", "Besiege den letzten Boss von Akt IV auf Hölle." },
    { "act5-hell", Scope::Player, 50, "Hell Conquered", "Defeat the last boss of Act V on Hell.", "Hölle bezwungen", "Besiege den letzten Boss von Akt V auf Hölle." },
    { "level-10", Scope::Player, 5, "Finding Your Feet", "Reach character level 10.", "Erste Schritte", "Erreiche Charakterstufe 10." },
    { "level-25", Scope::Player, 10, "Seasoned", "Reach character level 25.", "Erfahren", "Erreiche Charakterstufe 25." },
    { "level-50", Scope::Player, 20, "Veteran", "Reach character level 50.", "Veteran", "Erreiche Charakterstufe 50." },
    { "level-75", Scope::Player, 30, "Champion", "Reach character level 75.", "Champion", "Erreiche Charakterstufe 75." },
    { "level-99", Scope::Player, 50, "Ninety-Nine", "Reach character level 99.", "Neunundneunzig", "Erreiche Charakterstufe 99." },
    { "side-by-side", Scope::Group, 15, "Side by Side", "Defeat an act's last boss with at least one other hero in the game.", "Seite an Seite", "Besiege den letzten Boss eines Akts mit mindestens einem weiteren Helden im Spiel." },
    { "full-couch", Scope::Group, 25, "Full Couch", "Defeat an act's last boss with four heroes in the game.", "Volles Sofa", "Besiege den letzten Boss eines Akts mit vier Helden im Spiel." },
} };

[[nodiscard]] inline bool bit(const QuestBlock& block, int quest, int b) {
    const int index = quest * 16 + b;
    return (block[std::size_t(index >> 3)] >> (index & 7) & 1) != 0;
}

// Act `act` (0..4)'s last boss down on difficulty `diff` (0..2).
[[nodiscard]] inline bool boss_down(const Hero& hero, int act, int diff) {
    const auto& block = hero.quests[std::size_t(diff)];
    return bit(block, kLastQuest[std::size_t(act)], 0) || bit(block, kLastQuest[std::size_t(act)], kKillBit[std::size_t(act)]);
}

// Bit act + 5 * diff: every act boss this hero has down.
[[nodiscard]] inline std::uint16_t bosses(const Hero& hero) {
    std::uint16_t mask = 0;
    for (int diff = 0; diff < kDifficulties; ++diff)
        for (int act = 0; act < kActs; ++act)
            if (boss_down(hero, act, diff)) mask = std::uint16_t(mask | 1u << (act + kActs * diff));
    return mask;
}

// The player achievements this hero's state earns.
[[nodiscard]] inline std::vector<std::string_view> earned(const Hero& hero) {
    std::vector<std::string_view> out;
    for (int diff = 0; diff < kDifficulties; ++diff)
        if (bit(hero.quests[std::size_t(diff)], 1, 0) || bit(hero.quests[std::size_t(diff)], 1, 1)) { out.push_back("first-quest"); break; }
    const auto mask = bosses(hero);
    for (int diff = 0; diff < kDifficulties; ++diff)
        for (int act = 0; act < kActs; ++act)
            if (mask >> (act + kActs * diff) & 1) out.push_back(kAll[std::size_t(1 + act + kActs * diff)].id);
    for (std::size_t i = 0; i < kLevels.size(); ++i)
        if (hero.level >= kLevels[i]) out.push_back(kAll[16 + i].id);
    return out;
}

// The group achievements a hero earns now: `before` its boss mask when last
// looked at in this game, `now` the mask today, `heroes` how many are in the game.
[[nodiscard]] inline std::vector<std::string_view> together(std::uint16_t before, std::uint16_t now, int heroes) {
    std::vector<std::string_view> out;
    if ((now & ~before) == 0) return out;
    if (heroes >= 2) out.push_back("side-by-side");
    if (heroes >= 4) out.push_back("full-couch");
    return out;
}

}  // namespace d2d::couch::achievements

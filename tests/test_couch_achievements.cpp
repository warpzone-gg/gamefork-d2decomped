// SPDX-License-Identifier: GPL-3.0-or-later
// test-links: couch
// Couch kit achievements (couch/achievements.hpp): what a hero's quest block
// and level earn, the group ones only on a boss that falls in company, and
// the descriptor's [[achievements]] the same list as the header's.
#include <achievements.hpp>

#include <algorithm>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

namespace fs = std::filesystem;
using namespace d2d::couch::achievements;

namespace {
void set(Hero& hero, int diff, int quest, int b) {
    const int index = quest * 16 + b;
    hero.quests[std::size_t(diff)][std::size_t(index >> 3)] |= std::uint8_t(1u << (index & 7));
}
bool has(const std::vector<std::string_view>& ids, std::string_view id) { return std::ranges::find(ids, id) != ids.end(); }
}

int main() {
    // A new hero earns nothing.
    Hero hero;
    hero.level = 1;
    assert(earned(hero).empty());
    assert(bosses(hero) == 0);

    // The first quest: done (bit 0) or its reward due (bit 1), any difficulty.
    set(hero, 1, 1, 1);
    assert(has(earned(hero), "first-quest"));
    assert(earned(hero).size() == 1);
    // Another bit of that quest (it was given, bit 2) is not done.
    Hero given;
    set(given, 0, 1, 2);
    assert(earned(given).empty());

    // Act I on Normal: bit 1 at the kill, before the reward.
    Hero a1;
    set(a1, 0, 6, 1);
    assert(has(earned(a1), "act1-normal"));
    assert(!has(earned(a1), "act1-nightmare"));
    // Act II: bit 5 at Duriel's death; bit 1 is no kill there.
    Hero a2;
    set(a2, 0, 14, 1);
    assert(!has(earned(a2), "act2-normal"));
    set(a2, 0, 14, 5);
    assert(has(earned(a2), "act2-normal"));
    // Acts III-V: bit 0. Act V on Hell.
    Hero a5;
    set(a5, 2, 0x28, 0);
    assert(has(earned(a5), "act5-hell"));
    assert(bosses(a5) == 1u << (4 + 5 * 2));
    set(a5, 1, 0x16, 0);
    set(a5, 0, 0x1a, 0);
    assert(has(earned(a5), "act3-nightmare") && has(earned(a5), "act4-normal"));
    // Bit 14 (cleared by someone else) earns no boss.
    Hero other;
    set(other, 0, 0x28, 14);
    assert(bosses(other) == 0);

    // Levels: each step reached.
    Hero levels;
    levels.level = 50;
    const auto by_level = earned(levels);
    assert(has(by_level, "level-10") && has(by_level, "level-25") && has(by_level, "level-50"));
    assert(!has(by_level, "level-75") && !has(by_level, "level-99"));
    levels.level = 99;
    assert(has(earned(levels), "level-99"));

    // Group: only a boss that went down now, and only in company.
    assert(together(0, 1, 1).empty());                   // alone
    assert(together(1, 1, 4).empty());                   // already down before
    assert(together(0b10, 0b11, 2) == std::vector<std::string_view>{ "side-by-side" });
    assert(together(0, 1, 4) == (std::vector<std::string_view>{ "side-by-side", "full-couch" }));

    // Ids: unique, 1-32 of a-z 0-9 _ - . (descriptors.md), English and German text.
    std::set<std::string> ids;
    for (const auto& def : kAll) {
        assert(!def.id.empty() && def.id.size() <= 32);
        assert(std::ranges::all_of(def.id, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.'; }));
        assert(ids.insert(std::string(def.id)).second);
        assert(!def.name_en.empty() && def.name_en.size() <= 100 && def.description_en.size() <= 400);
        assert(!def.name_de.empty() && !def.description_de.empty());
    }
    // Everything earned() and together() can return is declared.
    Hero all;
    all.level = 99;
    for (int diff = 0; diff < kDifficulties; ++diff) {
        set(all, diff, 1, 0);
        for (int act = 0; act < kActs; ++act) set(all, diff, kLastQuest[std::size_t(act)], 0);
    }
    auto every = earned(all);
    for (const auto id : together(0, 1, 4)) every.push_back(id);
    assert(every.size() == kAll.size());
    for (const auto id : every) assert(ids.contains(std::string(id)));

    // The descriptor declares exactly these (the server refuses an id it does not list).
    const auto descriptor = fs::path(__FILE__).parent_path().parent_path() / "packaging" / "warpzone" / "diablo2-couch.toml";
    std::ifstream in(descriptor);
    assert(in);
    std::set<std::string> declared, icons;
    std::string current;
    bool in_achievement = false, features_on = false;
    for (std::string line; std::getline(in, line);) {
        if (line.starts_with("[")) in_achievement = line == "[[achievements]]";
        if (line == "achievements = true") features_on = true;
        if (in_achievement && line.starts_with("id = \"")) {
            current = line.substr(6, line.size() - 7);
            declared.insert(current);
        }
        // Each one points at our own icon, d2d-*/art/<id>.png in the package (apps/couch_warpzone.cmake).
        if (in_achievement && line == "icon = \"d2d-*/art/" + current + ".png\"") {
            assert(fs::exists(descriptor.parent_path() / "art" / (current + ".png")));
            icons.insert(current);
        }
    }
    assert(features_on);
    assert(declared == ids);
    assert(icons == ids);
    return 0;
}

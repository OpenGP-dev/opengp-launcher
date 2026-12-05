// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/rankings.h"

#include <array>
#include <cstdio>

namespace launcher::rankings {

namespace {

struct Cup {
  const char* name;
  const char* courses[2];
};

constexpr std::array<Cup, 8> kCups = {{
    {"Mario Cup", {"Mario Highway", "Mario Beach"}},
    {"DK Cup", {"DK Jungle", "Bananan Ruins"}},
    {"Wario Cup", {"Diamond City", "Snow Panic"}},
    {"Pac-Man Cup", {"Pac Mountain", "Pac Labyrinth"}},
    {"Bowser Cup", {"Bowser's Castle", "Castle Wall"}},
    {"Rainbow Cup", {"Rainbow Coaster", "Rainbow Downhill"}},
    {"Yoshi Cup", {"Yoshi Park 1", "Yoshi Park 2"}},
    {"Waluigi Cup", {"Arena Stadium", "Waluigi Stadium"}},
}};

constexpr std::array<const char*, 13> kCharacters = {
    "Mario", "Luigi", "Wario", "Peach", "Bowser", "Toad", "Donkey Kong",
    "Yoshi", "Pac-Man", "Ms. Pac-Man", "Blinky", "Waluigi", "Mametchi",
};

constexpr std::array<const char*, 3> kKarts = {"Standard", "Own kart", "Enhanced"};

}  // namespace

const char* gp2_cup(int course) { return course >= 0 && course < kGp2Courses ? kCups[course / 2].name : ""; }

const char* gp2_course(int course) {
  return course >= 0 && course < kGp2Courses ? kCups[course / 2].courses[course % 2] : "";
}

const char* gp2_character(int character) {
  return character >= 0 && character < static_cast<int>(kCharacters.size()) ? kCharacters[character] : "";
}

const char* gp2_kart(int kart) { return kart >= 0 && kart < static_cast<int>(kKarts.size()) ? kKarts[kart] : ""; }

const char* gp2_engine(int engine_class) {
  return engine_class == 1 ? "100cc" : engine_class == 2 ? "150cc" : "";
}

std::string format_time(long long ms) {
  if (ms < 0) ms = 0;
  char text[32];
  std::snprintf(text, sizeof text, "%lld'%02lld\"%03lld", ms / 60000, ms / 1000 % 60, ms % 1000);
  return text;
}

}  // namespace launcher::rankings

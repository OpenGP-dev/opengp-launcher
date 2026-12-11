// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/rankings.h"

#include <array>
#include <cstddef>
#include <cstdio>
#include <initializer_list>

namespace launcher::rankings {

namespace {

struct Cup {
  const char* name;
  const char* courses[2];
};

// By cup, from the Mario Cup (cup 1); GP 1 has the first 6.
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

// By the games' character number; GP 1 has the first 11.
constexpr std::array<const char*, 13> kCharacters = {
    "Mario", "Luigi", "Wario", "Peach", "Bowser", "Toad", "Donkey Kong",
    "Yoshi", "Pac-Man", "Ms. Pac-Man", "Blinky", "Waluigi", "Mametchi",
};

constexpr std::array<const char*, 3> kKarts = {"Standard", "Own kart", "Enhanced"};

}  // namespace

const Board* board(const std::string& name) {
  for (const Board* b : {&kGp2, &kGp1})
    if (name == b->game || name == b->game_id) return b;
  return nullptr;
}

const char* cup(const Board& board, int course) {
  return course >= 0 && course < board.courses ? kCups[static_cast<std::size_t>(course / 2)].name : "";
}

const char* course(const Board& board, int course) {
  return course >= 0 && course < board.courses ? kCups[static_cast<std::size_t>(course / 2)].courses[course % 2] : "";
}

const char* character(const Board& board, int character) {
  return character >= 0 && character < board.characters ? kCharacters[static_cast<std::size_t>(character)] : "";
}

const char* kart(const Board& board, int kart) {
  return board.karts && kart >= 0 && kart < static_cast<int>(kKarts.size()) ? kKarts[static_cast<std::size_t>(kart)]
                                                                            : "";
}

const char* engine(const Board& board, int engine_class) {
  for (std::size_t i = 0; i < board.engines.size(); ++i)
    if (board.engines[i] == engine_class) return board.engine_names[i];
  return "";
}

std::string format_time(long long ms) {
  if (ms < 0) ms = 0;
  char text[32];
  std::snprintf(text, sizeof text, "%lld'%02lld\"%03lld", ms / 60000, ms / 1000 % 60, ms % 1000);
  return text;
}

}  // namespace launcher::rankings

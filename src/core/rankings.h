// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Internet Ranking's names and times: what the Rankings tab shows for the
// numbers OpenGP's services send (OpenGP-dev/opengp-services, its
// docs/api.md). A course is (cup - 1) * 2 + n, n 0 for the cup's first course
// and 1 for its second; the names are OpenGP's (games/common/status.h), the
// same in both games, GP 1 having the first 6 cups and 11 characters.
#pragma once

#include <array>
#include <string>

namespace launcher::rankings {

// A game on the Internet Ranking.
struct Board {
  const char* game;      // in the services' paths: "gp2", "gp1"
  const char* game_id;   // GGPE02
  int courses, characters;
  std::array<int, 2> engines;               // its Time Attack classes, slower first, by the services' numbers
  std::array<const char*, 2> engine_names;  // theirs: "100cc", "150cc"
  bool karts;                               // its times say which kart (GP 1's passwords don't)
};

inline constexpr Board kGp2{"gp2", "GGPE02", 16, 13, {1, 2}, {"100cc", "150cc"}, true};
inline constexpr Board kGp1{"gp1", "GGPE01", 12, 11, {0, 1}, {"50cc", "150cc"}, false};

// The board of "gp2" or "gp1", or of a game ID (GGPE02); null for another.
const Board* board(const std::string& name);

// "" for a number the game doesn't have.
const char* cup(const Board& board, int course);
const char* course(const Board& board, int course);
const char* character(const Board& board, int character);
const char* kart(const Board& board, int kart);  // GP 2: 0 standard, 1 the character's own, 2 enhanced
const char* engine(const Board& board, int engine_class);

// 1'55"494, as the game shows a time.
std::string format_time(long long ms);

}  // namespace launcher::rankings

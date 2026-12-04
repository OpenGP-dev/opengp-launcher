// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Internet Ranking's names and times (GP 2): what the Rankings tab shows
// for the numbers OpenGP's services send (OpenGP-dev/opengp-services, its
// docs/api.md). A course is (cup - 1) * 2 + n, n 0 for the cup's first course
// and 1 for its second; the names are OpenGP's (games/common/status.h).
#pragma once

#include <string>

namespace launcher::rankings {

inline constexpr int kGp2Courses = 16;

// "" for a number the game doesn't have.
const char* gp2_cup(int course);
const char* gp2_course(int course);
const char* gp2_character(int character);
const char* gp2_kart(int kart);
// 1 100cc, 2 150cc (GP 2's Time Attack classes).
const char* gp2_engine(int engine_class);

// 1'55"494, as the game shows a time.
std::string format_time(long long ms);

}  // namespace launcher::rankings

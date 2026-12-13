// SPDX-License-Identifier: GPL-3.0-or-later
//
// Moves of files that can all be put back, for a change that must happen
// whole or not at all (an update, restoring a backup). Nothing is copied or
// deleted: a move is a rename, so both places must be on the same drive.
#pragma once

#include <string>
#include <vector>

#include "core/home.h"

namespace launcher {

class MoveJournal {
 public:
  // Moves `from` to `to`, making the folders on the way. False if it could
  // not: why() says so, and nothing has changed.
  bool move(const fs::path& from, const fs::path& to);
  const std::string& why() const { return why_; }

  // Puts everything back, the last move first. Returns "" if it all went
  // back, else the first that did not and why: "<path> (<reason>)".
  std::string undo();

  int moves() const { return static_cast<int>(done_.size()); }
  // For the tests: the move after this many fails (never, if negative).
  int fail_after = -1;

 private:
  struct Move {
    fs::path from, to;
  };
  std::vector<Move> done_;
  std::string why_;
};

}  // namespace launcher

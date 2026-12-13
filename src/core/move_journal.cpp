// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/move_journal.h"

namespace launcher {

bool MoveJournal::move(const fs::path& from, const fs::path& to) {
  std::error_code ec;
  if (fail_after >= 0 && moves() >= fail_after) ec = std::make_error_code(std::errc::io_error);
  if (!ec) fs::create_directories(to.parent_path(), ec);
  if (!ec) fs::rename(from, to, ec);
  if (ec) {
    why_ = "could not move " + utf8(from) + " to " + utf8(to) + ": " + ec.message();
    return false;
  }
  done_.push_back({from, to});
  return true;
}

std::string MoveJournal::undo() {
  std::string not_undone;
  for (auto it = done_.rbegin(); it != done_.rend(); ++it) {
    std::error_code ec;
    fs::create_directories(it->from.parent_path(), ec);  // an empty folder taken out on the way
    fs::rename(it->to, it->from, ec);
    if (ec && not_undone.empty()) not_undone = utf8(it->from) + " (" + ec.message() + ")";
  }
  done_.clear();
  return not_undone;
}

}  // namespace launcher

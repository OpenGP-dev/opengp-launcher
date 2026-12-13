// SPDX-License-Identifier: GPL-3.0-or-later
//
// What is running: a program the launcher started and waits for (a game, or
// Arcade GDX), or a game found running from this user folder that something
// else started (its shortcut, an earlier launcher). The launcher starts one
// program at a time, and none while a game runs.
//
// Whatever runs has the controllers. A game also has the settings, the saves
// and the sign-in while it runs: the launcher's changes to them would be
// undone when the game saves.
#pragma once

#include <QObject>
#include <QString>
#include <functional>
#include <string>
#include <vector>

#include "core/game_process.h"
#include "core/home.h"

namespace launcher {

class GameRun : public QObject {
  Q_OBJECT

 public:
  struct Program {
    QString id;    // a game's ID; else the name of its log (user/logs/<id>.log)
    QString name;  // what to call it when it is in the way of another
    std::string exe;
    std::vector<std::string> args;
    std::vector<std::string> unset_env;  // taken out of the environment it gets
    bool game = true;                    // one of OpenGP's games (see above)
    bool on_launch = true;               // the launcher minimises or closes, as the player chose
  };
  using Ended = std::function<void(const GameProcess::Result&)>;

  explicit GameRun(const Home& home, QObject* parent = nullptr);

  bool running() const { return !started_.isEmpty() || !elsewhere_.isEmpty(); }
  // The game that is running, however it was started, or "".
  QString game() const { return started_is_game_ ? started_ : elsewhere_; }
  // Whether the launcher started `id` and it has not ended.
  bool started_here(const QString& id) const { return started_ == id; }

  // Starts `program` and returns; `ended` is called once it has ended, if
  // `context` still exists then. False with why if it could not be started
  // (something else is running, for one).
  bool start(const Program& program, QObject* context, Ended ended, QString* error);

 signals:
  // running() is about to change, or has: emitted before a program starts,
  // for the launcher to let go of the controllers first.
  void runningChanged();
  void gameChanged();  // likewise, for game()
  void launched();     // a program has started that asked for the on-launch step

 private:
  // Makes a change to what runs, and says what it changed.
  template <typename Fn>
  void change(Fn fn);
  void end_started();
  void look_elsewhere();

  const Home& home_;
  QString started_;              // the program the launcher started
  bool started_is_game_ = false;
  QString name_;                 // its Program::name
  QString elsewhere_;            // the game something else started
  bool lock_was_free_ = false;   // and its lock was free at the last look
};

}  // namespace launcher

// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/game_run.h"

#include <QCoreApplication>
#include <QPointer>
#include <QTimer>
#include <memory>
#include <thread>

#include "core/user_data.h"

namespace launcher {

GameRun::GameRun(const Home& home, QObject* parent) : QObject(parent), home_(home) {
  if (home_.games.empty()) return;
  auto* timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &GameRun::look_elsewhere);
  timer->start(1000);
  // The first look once the event loop runs, when the settings and controls
  // are listening.
  QMetaObject::invokeMethod(this, &GameRun::look_elsewhere, Qt::QueuedConnection);
}

template <typename Fn>
void GameRun::change(Fn fn) {
  const bool was_running = running();
  const QString was_game = game();
  fn();
  if (running() != was_running) emit runningChanged();
  if (game() != was_game) emit gameChanged();
}

void GameRun::end_started() {
  change([&] {
    started_.clear();
    started_is_game_ = false;
  });
}

bool GameRun::start(const Program& program, QObject* context, Ended ended, QString* error) {
  if (running()) {
    *error = game().isEmpty() ? QStringLiteral("Close ") + name_ + QStringLiteral(" first.")
                              : QStringLiteral("Close the game that's running first.");
    return false;
  }
  // Before it starts: it wants the controllers.
  change([&] {
    started_ = program.id;
    started_is_game_ = program.game;
    name_ = program.name;
  });
  const fs::path log = next_log(home_.user_dir, program.id.toStdString());
  auto process = std::make_shared<GameProcess>();
  std::string why;
  if (!process->start(program.exe, program.args, utf8(log), &why, program.unset_env)) {
    end_started();
    *error = QString::fromStdString(why);
    return false;
  }
  // The thread that waits for it may outlive the launcher's objects.
  std::thread([run = QPointer<GameRun>(this), context = QPointer<QObject>(context), process, ended = std::move(ended)] {
    const GameProcess::Result result = process->wait();
    QCoreApplication* app = QCoreApplication::instance();
    if (!app) return;
    QMetaObject::invokeMethod(app, [run, context, result, ended] {
      if (!run) return;
      run->end_started();
      if (context) ended(result);
    }, Qt::QueuedConnection);
  }).detach();
  if (program.on_launch) emit launched();
  return true;
}

void GameRun::look_elsewhere() {
  if (started_is_game_) return;  // the launcher's own: it sees that end, and the lock is its
  QString id;
  for (const Game& g : home_.games)
    if (id.isEmpty() && game_running(home_.user_dir, g.info.id)) id = QString::fromStdString(g.info.id);
  // A game restarting itself (its test menu) lets go of its lock for a moment:
  // it has ended only when its lock is free at two looks in a row.
  if (!elsewhere_.isEmpty() && id.isEmpty() && !lock_was_free_) {
    lock_was_free_ = true;
    return;
  }
  lock_was_free_ = false;
  if (id == elsewhere_) return;
  // One ends before another starts, for those who listen.
  if (!elsewhere_.isEmpty()) change([&] { elsewhere_.clear(); });
  if (!id.isEmpty()) change([&] { elsewhere_ = id; });
}

}  // namespace launcher

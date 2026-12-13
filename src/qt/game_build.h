// SPDX-License-Identifier: GPL-3.0-or-later
//
// Building a game from the player's disc image, one at a time: a package's
// game with OpenGP's installer (on a thread), a source tree's with CMake
// (core/source_build.h). A failed install's output is kept in
// user/logs/install-<id>.log; CMake's is in build/<preset>/launcher-build.log.
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <string>
#include <thread>
#include <vector>

#include "core/home.h"

class QFile;
class QProcess;

namespace launcher {

class GameBuild : public QObject {
  Q_OBJECT

 public:
  enum class Result { Built, Stopped, Failed };

  explicit GameBuild(const Home& home, QObject* parent = nullptr);
  ~GameBuild() override;

  const QString& id() const { return id_; }                    // the game being built, or ""
  const QString& text() const { return text_; }                // what the build is doing
  double progress() const { return progress_; }                // 0 to 1, or -1 when it can't say
  bool stopping() const { return cancel_ && !id_.isEmpty(); }  // Stop was pressed: the build is ending

  // Builds `game` from `image`. Not while another is being built.
  void start(const Game& game, const QString& image);
  void stop();

 signals:
  void changed();          // id() or stopping()
  void progressChanged();  // text() or progress()
  // After changed(): how the build of `id` went, and why it failed.
  void finished(const QString& id, launcher::GameBuild::Result result, const QString& error);

 private:
  void install(const Game& game, const QString& image);
  void build_from_source(const Game& game, const QString& image);
  void next_cmake_step();
  void cmake_output();
  void line(const QString& line);
  void finish(bool ok, const QString& error);

  const Home& home_;
  QString id_, text_;
  double progress_ = -1;
  QStringList log_;  // every line so far
  std::atomic<bool> cancel_{false};
  std::thread thread_;                                 // the installer, or reading a source tree's main.dol
  std::vector<std::vector<std::string>> cmake_steps_;  // the CMake commands still to run
  QProcess* cmake_ = nullptr;                          // the one running
  QFile* cmake_log_ = nullptr;                         // what they print
  QString cmake_partial_, cmake_error_;                // a line not finished yet; the first error
};

}  // namespace launcher

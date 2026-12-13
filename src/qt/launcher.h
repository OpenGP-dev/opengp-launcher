// SPDX-License-Identifier: GPL-3.0-or-later
//
// The launcher's state for QML: the games and what can be done with them
// (play, build, add a disc image), and the game that is running.
#pragma once

#include <QObject>
#include <QStringList>
#include <QUrl>
#include <QtQmlIntegration>
#include <atomic>
#include <set>
#include <thread>
#include <vector>

#include "core/home.h"
#include "core/library.h"
#include "core/prefs.h"
#include "qt/game_build.h"
#include "qt/game_list.h"
#include "qt/game_run.h"
#include "qt/image_verifier.h"

class QJSEngine;
class QQmlEngine;

namespace launcher {

class Launcher : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(GameList* games READ games CONSTANT)
  Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentChanged)
  Q_PROPERTY(QString currentId READ currentId NOTIFY currentChanged)
  Q_PROPERTY(bool isPackage READ isPackage CONSTANT)
  Q_PROPERTY(QString homePath READ homePath CONSTANT)
  Q_PROPERTY(QString userPath READ userPath CONSTANT)
  Q_PROPERTY(QString homeError READ homeError CONSTANT)
  // The heading for homeError ("" for the usual "OpenGP isn't in this folder").
  Q_PROPERTY(QString homeErrorTitle READ homeErrorTitle CONSTANT)
  // Files in the ISO folder that are not usable images, and why.
  Q_PROPERTY(QStringList skippedImages READ skippedImages NOTIFY checkingChanged)
  Q_PROPERTY(QString launcherVersion READ launcherVersion CONSTANT)
  Q_PROPERTY(QString openGPVersion READ openGPVersion CONSTANT)
  Q_PROPERTY(bool checking READ checking NOTIFY checkingChanged)
  Q_PROPERTY(QString buildingId READ buildingId NOTIFY buildingChanged)
  Q_PROPERTY(QString progressText READ progressText NOTIFY progressChanged)
  Q_PROPERTY(bool stopping READ stopping NOTIFY progressChanged)  // Stop was pressed: the build is ending
  Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
  Q_PROPERTY(QString runningId READ runningId NOTIFY runningChanged)
  // Something is going on that nothing else is started beside: a game or
  // Arcade GDX runs, or a game is being built.
  Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
  Q_PROPERTY(QString verifyingId READ verifyingId NOTIFY verifyChanged)
  Q_PROPERTY(double verifyProgress READ verifyProgress NOTIFY verifyChanged)
  Q_PROPERTY(int onLaunch READ onLaunch WRITE setOnLaunch NOTIFY prefsChanged)

 public:
  // A game's gameState is how it was found: one of the first five. Its
  // activity is that, unless it is being built or played: then one of the
  // last three.
  enum State { NoImage, NotBuilt, OutOfDate, Ready, Checking, Building, Stopping, Playing };
  Q_ENUM(State)

  // A disc image against the known good dumps (core/dump_check.h).
  enum DumpState { NotChecked = -1, DumpGood, DumpKnownBad, DumpUnknown };
  Q_ENUM(DumpState)

  Launcher(Home home, QString home_error, QString prefs_path, QObject* parent = nullptr);
  ~Launcher() override;

  static Launcher* create(QQmlEngine*, QJSEngine*);
  static Launcher* instance() { return instance_; }

  const Home& home() const { return home_; }
  Prefs& prefs() { return prefs_; }
  void save_prefs();
  const GameRun& run() const { return run_; }  // what is running: a game, or Arcade GDX
  // Starts a program, unless the launcher is busy: then, or if it can't be
  // started, the player is told why and this is false. `ended` as GameRun's.
  bool start(const GameRun::Program& program, QObject* context, GameRun::Ended ended);

  GameList* games() { return &games_; }
  int currentIndex() const { return current_; }
  void setCurrentIndex(int index);
  QString currentId() const;
  bool isPackage() const { return home_.package; }
  QString homePath() const;
  QString userPath() const;
  QString homeError() const { return home_error_; }
  QString homeErrorTitle() const { return home_error_title_; }
  void setHomeErrorTitle(const QString& title) { home_error_title_ = title; }
  QStringList skippedImages() const { return skipped_images_; }
  QString launcherVersion() const;
  QString openGPVersion() const;
  bool checking() const { return checking_; }
  QString buildingId() const { return build_.id(); }
  QString progressText() const { return build_.text(); }
  bool stopping() const { return build_.stopping(); }
  double progress() const { return build_.progress(); }
  QString runningId() const { return run_.game(); }
  bool busy() const { return run_.running() || !build_.id().isEmpty(); }
  QString verifyingId() const { return verifier_.id(); }
  double verifyProgress() const { return verifier_.progress(); }
  int onLaunch() const { return static_cast<int>(prefs_.on_launch); }
  void setOnLaunch(int value);

  // Looks at the games again: their images, builds and pictures.
  Q_INVOKABLE void refresh();
  Q_INVOKABLE void play(int index, bool testMenu = false, bool gameLog = false);
  Q_INVOKABLE void addImage(const QUrl& file);
  // Clears the message about a disc image that could not be added.
  Q_INVOKABLE void dismissImageError(int index);
  Q_INVOKABLE void build(int index);
  Q_INVOKABLE void cancelBuild();
  Q_INVOKABLE void removeBuild(int index);
  // Checks the game's disc image against the known good dumps again.
  Q_INVOKABLE void checkImage(int index);
  // "home", "user", "screenshots", "logs", "iso", "backups" or "image" (shows the current game's disc image)
  Q_INVOKABLE void openFolder(const QString& which);
  Q_INVOKABLE void openLink(const QString& url);

 signals:
  void currentChanged();
  void checkingChanged();
  void buildingChanged();
  void progressChanged();
  void runningChanged();
  void busyChanged();
  void verifyChanged();
  void prefsChanged();
  void message(const QString& text, bool error);
  void minimizeRequested();
  void raiseRequested();  // something went wrong in a game: show the window
  void quitRequested();

 private:
  void apply_statuses(int generation, const std::vector<GameStatus>& statuses, const QStringList& skipped);
  void make_missing_art();
  void set_image_error(int row, const QString& error);
  int activity_of(const GameList::Entry& entry) const;
  // A game's entry changed: shown with its activity.
  void update_game(int row, GameList::Entry entry);
  void update_activities();  // a build or a game started or ended
  // `started`: when the game was started.
  void game_ended(const QString& id, const GameProcess::Result& result, fs::file_time_type started);
  void build_finished(const QString& id, GameBuild::Result result, const QString& error);
  // Disc images are checked one at a time, in the background, when there is
  // no check of them yet (prefs_.image_checks).
  void verify_next();
  void image_verified(const ImageVerifier::Outcome& outcome);
  const ImageCheck* current_check(const QString& id, const QString& image) const;
  int row_of(const QString& id) const;

  static inline Launcher* instance_ = nullptr;
  Home home_;
  QString home_error_, prefs_path_;
  QString home_error_title_;
  QStringList skipped_images_;
  Prefs prefs_;
  GameRun run_{home_};
  GameList games_;
  GameBuild build_{home_};
  ImageVerifier verifier_;
  int current_ = 0;
  bool checking_ = false;
  int generation_ = 0;
  std::thread check_thread_, art_thread_;
  std::atomic<bool> closing_{false};  // the launcher is closing: no more pictures
  bool art_running_ = false, check_again_ = false;
  std::set<std::string> verify_failed_;  // images that could not be read: not again until asked
  std::set<std::string> art_failed_;     // images no pictures could be made from: not again until one is added
};

}  // namespace launcher

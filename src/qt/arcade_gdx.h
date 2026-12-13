// SPDX-License-Identifier: GPL-3.0-or-later
//
// Arcade GDX on the GP DX page (core/arcade_gdx.h): the player points the
// launcher at their copy once, the launcher checks it (--version) and keeps
// its path in launcher.toml, then starts it to play or to set it up. Its
// output goes to user/logs/arcade-gdx.log.
#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQmlIntegration>
#include <functional>

class QJSEngine;
class QProcess;
class QQmlEngine;

namespace launcher {

class Launcher;

class ArcadeGdx : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(int state READ state NOTIFY changed)
  Q_PROPERTY(QString program READ program NOTIFY changed)  // its path, as the player picked it (while Checking: the one asked)
  Q_PROPERTY(QString version READ version NOTIFY changed)
  Q_PROPERTY(QString problem READ problem NOTIFY changed)  // why it can't be used (state Problem)
  Q_PROPERTY(bool running READ running NOTIFY changed)

 public:
  // None: the player hasn't pointed the launcher at it. Checking: asking it
  // its version. Ready: it answered. Problem: it didn't (see problem).
  enum State { None, Checking, Ready, Problem };
  Q_ENUM(State)

  explicit ArcadeGdx(Launcher& launcher, QObject* parent = nullptr);
  ~ArcadeGdx() override;
  static ArcadeGdx* create(QQmlEngine*, QJSEngine*);

  int state() const { return probe_ ? Checking : state_; }
  QString program() const { return probe_ ? probing_ : program_; }
  QString version() const { return version_; }
  QString problem() const { return problem_; }
  bool running() const;

  // The player picked its program: check it, and keep it if it's Arcade GDX.
  Q_INVOKABLE void choose(const QUrl& file);
  Q_INVOKABLE void forget();
  Q_INVOKABLE void play();
  Q_INVOKABLE void configure();  // its controls, Banapass cards and options

 signals:
  void changed();

 private:
  // Asks `path` its version, then calls `done` with it, or with "" and why
  // it can't be used (`missing`: what to say if there is no such file).
  // State is Checking until then. A probe still going is dropped.
  using Probed = std::function<void(const QString& version, const QString& why)>;
  void probe(const QString& path, const QString& missing, Probed done);
  void cancel_probe();
  void run(bool playing);

  static inline ArcadeGdx* instance_ = nullptr;
  Launcher& launcher_;
  int state_ = None;  // None, Ready or Problem: what the last answer left
  QString program_, version_, problem_;
  QProcess* probe_ = nullptr;  // the --version being asked,
  QString probing_;            // and of which file
};

}  // namespace launcher

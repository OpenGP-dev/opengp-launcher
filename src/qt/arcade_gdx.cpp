// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/arcade_gdx.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlEngine>
#include <QTimer>
#include <memory>
#include <thread>

#include "core/arcade_gdx.h"
#include "core/game_process.h"
#include "core/user_data.h"
#include "qt/launcher.h"

namespace launcher {

namespace {

constexpr int kCheckTimeoutMs = 60000;  // an AppImage mounts itself first
const char* const kLogId = "arcade-gdx";  // user/logs/arcade-gdx.log

QString qs(const std::string& s) { return QString::fromStdString(s); }

// Runs `fn` on the UI thread later, if `target` still exists then.
template <typename Fn>
void post(QObject* target, Fn fn) {
  QPointer<QObject> guard(target);
  if (QCoreApplication* app = QCoreApplication::instance())
    QMetaObject::invokeMethod(app, [guard, fn = std::move(fn)] {
      if (guard) fn();
    }, Qt::QueuedConnection);
}

}  // namespace

ArcadeGdx::ArcadeGdx(Launcher& launcher, QObject* parent) : QObject(parent), launcher_(launcher) {
  instance_ = this;
  // The copy the player picked before: still there, and still Arcade GDX?
  if (const QString saved = qs(launcher_.prefs().arcade_gdx); !saved.isEmpty()) {
    program_ = saved;
    check(saved, false);
  }
}

ArcadeGdx::~ArcadeGdx() {
  if (check_) {
    check_->disconnect(this);
    check_->kill();
    check_->waitForFinished(1000);
  }
  if (instance_ == this) instance_ = nullptr;
}

ArcadeGdx* ArcadeGdx::create(QQmlEngine*, QJSEngine*) {
  QJSEngine::setObjectOwnership(instance_, QJSEngine::CppOwnership);
  return instance_;
}

void ArcadeGdx::set_state(State state, const QString& problem) {
  state_ = state;
  problem_ = problem;
  emit changed();
}

void ArcadeGdx::choose(const QUrl& file) {
  if (running_) return;
  check(file.isLocalFile() ? file.toLocalFile() : file.toString(), true);
}

void ArcadeGdx::forget() {
  if (running_) return;
  if (check_) {
    check_->disconnect(this);
    check_->kill();
    check_->deleteLater();
    check_ = nullptr;
  }
  program_.clear();
  version_.clear();
  launcher_.prefs().arcade_gdx.clear();
  launcher_.save_prefs();
  set_state(None);
}

void ArcadeGdx::check(const QString& path, bool keep_old) {
  if (check_) {
    check_->disconnect(this);
    check_->kill();
    check_->deleteLater();
    check_ = nullptr;
  }
  const QFileInfo info(path);
  if (!info.isFile()) {
    finish_check(path, keep_old, false,
                 keep_old ? QStringLiteral("that isn't a file") : QStringLiteral("it isn't there any more"));
    return;
  }
#ifndef _WIN32
  // A downloaded AppImage isn't marked as a program until the player says so.
  if (!info.isExecutable()) {
    finish_check(path, keep_old, false,
                 QStringLiteral("it isn't allowed to run as a program. In its Properties (Permissions), "
                                "allow it to run, then choose it again"));
    return;
  }
#endif

  // "Checking" while it answers (a moment, or longer for an AppImage). A copy
  // the player has just picked replaces the one kept only once it answers.
  const int state_before = state_;
  const QString problem_before = problem_;
  if (!keep_old) program_ = path;
  set_state(Checking);

  auto* process = new QProcess(this);
  check_ = process;
  QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
  for (const std::string& name : arcade_gdx_unset_env()) env.remove(qs(name));
  process->setProcessEnvironment(env);
  process->setProcessChannelMode(QProcess::MergedChannels);
  process->setWorkingDirectory(info.absolutePath());
  process->setProgram(info.absoluteFilePath());
  QStringList args;
  for (const std::string& a : arcade_gdx_args(ArcadeGdxAction::Version)) args << qs(a);
  process->setArguments(args);

  auto done = [this, process, path, keep_old, state_before, problem_before](bool ran, const QString& text) {
    if (check_ != process) return;
    check_ = nullptr;
    process->deleteLater();
    if (keep_old) {
      state_ = state_before;
      problem_ = problem_before;
    }
    finish_check(path, keep_old, ran, text);
  };
  auto* timer = new QTimer(process);
  timer->setSingleShot(true);
  connect(timer, &QTimer::timeout, process, [process, done] {
    process->disconnect();
    process->kill();
    done(false, QStringLiteral("it didn't answer within a minute"));
  });
  connect(process, &QProcess::finished, this, [process, done](int, QProcess::ExitStatus) {
    done(true, QString::fromUtf8(process->readAll()));
  });
  connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) done(false, process->errorString());
  });
  timer->start(kCheckTimeoutMs);
  process->start();
}

void ArcadeGdx::finish_check(const QString& path, bool keep_old, bool ran, const QString& output) {
  const QString name = QFileInfo(path).fileName();
  const std::string version = ran ? arcade_gdx_version(output.toStdString()) : std::string();
  if (!version.empty()) {
    program_ = path;
    version_ = qs(version);
    if (launcher_.prefs().arcade_gdx != path.toStdString()) {
      launcher_.prefs().arcade_gdx = path.toStdString();
      launcher_.save_prefs();
    }
    set_state(Ready);
    return;
  }
  const QString why = ran ? name + QStringLiteral(" didn't answer the way Arcade GDX does. Choose ArcadeGDX.exe, "
                                                  "ArcadeGDX.sh or the .AppImage from its release.")
                          : QStringLiteral("Can't use ") + name + QStringLiteral(": ") + output + QStringLiteral(".");
  if (keep_old) {
    emit changed();  // the old one, as it was
    emit message(why, true);
    return;
  }
  program_ = path;
  version_.clear();
  set_state(Problem, why);
}

void ArcadeGdx::play() { run(true); }
void ArcadeGdx::configure() { run(false); }

void ArcadeGdx::run(bool playing) {
  if (state_ != Ready || running_) return;
  if (!launcher_.runningId().isEmpty()) {
    emit message(QStringLiteral("Close the game that's running first."), true);
    return;
  }
  const fs::path log = next_log(launcher_.home().user_dir, kLogId);
  auto process = std::make_shared<GameProcess>();
  std::string error;
  emit started(playing);
  if (!process->start(program_.toStdString(),
                      arcade_gdx_args(playing ? ArcadeGdxAction::Play : ArcadeGdxAction::Config), utf8(log), &error,
                      arcade_gdx_unset_env())) {
    emit ended();
    emit message(qs(error), true);
    return;
  }
  running_ = true;
  emit changed();
  std::thread([this, process] {
    const GameProcess::Result r = process->wait();
    post(this, [this, r] {
      running_ = false;
      emit changed();
      emit ended();
      if (r.crashed || r.exit_code != 0) {
        emit message(QStringLiteral("Arcade GDX stopped with an error (exit code %1). What it printed is in "
                                    "logs/%2.log, in OpenGP's user folder.")
                         .arg(r.exit_code)
                         .arg(QLatin1String(kLogId)),
                     true);
      }
    });
  }).detach();

  if (playing) {
    if (launcher_.prefs().on_launch == OnLaunch::Minimize) emit launcher_.minimizeRequested();
    else if (launcher_.prefs().on_launch == OnLaunch::Close) emit launcher_.quitRequested();
  }
}

}  // namespace launcher

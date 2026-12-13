// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/arcade_gdx.h"

#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQmlEngine>
#include <QTimer>

#include "core/arcade_gdx.h"
#include "qt/launcher.h"

namespace launcher {

namespace {

constexpr int kCheckTimeoutMs = 60000;  // an AppImage mounts itself first
const QLatin1String kLogId("arcade-gdx");  // user/logs/arcade-gdx.log

QString qs(const std::string& s) { return QString::fromStdString(s); }

// Why a file can't be used, as the player is told.
QString cant_use(const QString& path, const QString& why) {
  return QStringLiteral("Can't use ") + QFileInfo(path).fileName() + QStringLiteral(": ") + why + QStringLiteral(".");
}

}  // namespace

ArcadeGdx::ArcadeGdx(Launcher& launcher, QObject* parent) : QObject(parent), launcher_(launcher) {
  instance_ = this;
  connect(&launcher_.run(), &GameRun::runningChanged, this, &ArcadeGdx::changed);
  // The copy the player picked before: still there, and still Arcade GDX?
  if (const QString saved = qs(launcher_.prefs().arcade_gdx); !saved.isEmpty()) {
    program_ = saved;
    probe(saved, QStringLiteral("it isn't there any more"), [this](const QString& version, const QString& why) {
      version_ = version;
      state_ = version.isEmpty() ? Problem : Ready;
      problem_ = why;
    });
  }
}

ArcadeGdx::~ArcadeGdx() {
  if (probe_) {
    probe_->disconnect(this);
    probe_->kill();
    probe_->waitForFinished(1000);
  }
  if (instance_ == this) instance_ = nullptr;
}

ArcadeGdx* ArcadeGdx::create(QQmlEngine*, QJSEngine*) {
  QJSEngine::setObjectOwnership(instance_, QJSEngine::CppOwnership);
  return instance_;
}

bool ArcadeGdx::running() const { return launcher_.run().started_here(kLogId); }

void ArcadeGdx::choose(const QUrl& file) {
  if (running()) return;
  const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
  probe(path, QStringLiteral("that isn't a file"), [this, path](const QString& version, const QString& why) {
    // Not Arcade GDX: the copy kept before stays as it was.
    if (version.isEmpty()) {
      emit launcher_.message(why, true);
      return;
    }
    program_ = path;
    version_ = version;
    state_ = Ready;
    problem_.clear();
    launcher_.prefs().arcade_gdx = path.toStdString();
    launcher_.save_prefs();
  });
}

void ArcadeGdx::forget() {
  if (running()) return;
  cancel_probe();
  program_.clear();
  version_.clear();
  problem_.clear();
  state_ = None;
  launcher_.prefs().arcade_gdx.clear();
  launcher_.save_prefs();
  emit changed();
}

void ArcadeGdx::cancel_probe() {
  if (!probe_) return;
  probe_->disconnect(this);
  probe_->kill();
  probe_->deleteLater();
  probe_ = nullptr;
  probing_.clear();
}

void ArcadeGdx::probe(const QString& path, const QString& missing, Probed done) {
  cancel_probe();
  auto answer = [this, path, done = std::move(done)](const QString& version, const QString& why) {
    probe_ = nullptr;
    probing_.clear();
    done(version, why);
    emit changed();
  };
  const QFileInfo info(path);
  if (!info.isFile()) {
    answer({}, cant_use(path, missing));
    return;
  }
#ifndef _WIN32
  // A downloaded AppImage isn't marked as a program until the player says so.
  if (!info.isExecutable()) {
    answer({}, cant_use(path, QStringLiteral("it isn't allowed to run as a program. In its Properties (Permissions), "
                                             "allow it to run, then choose it again")));
    return;
  }
#endif

  auto* process = new QProcess(this);
  probe_ = process;
  probing_ = path;
  emit changed();  // "Checking" while it answers (a moment, or longer for an AppImage)
  QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
  for (const std::string& name : arcade_gdx_unset_env()) env.remove(qs(name));
  process->setProcessEnvironment(env);
  process->setProcessChannelMode(QProcess::MergedChannels);
  process->setWorkingDirectory(info.absolutePath());
  process->setProgram(info.absoluteFilePath());
  QStringList args;
  for (const std::string& a : arcade_gdx_args(ArcadeGdxAction::Version)) args << qs(a);
  process->setArguments(args);

  // Once: when it ends, can't start or takes too long.
  auto finish = [this, process, path, answer](const QString& why) {
    if (probe_ != process) return;
    const QString version = why.isEmpty() ? qs(arcade_gdx_version(process->readAll().toStdString())) : QString();
    process->disconnect(this);
    process->kill();
    process->deleteLater();
    if (!version.isEmpty()) answer(version, {});
    else if (!why.isEmpty()) answer({}, cant_use(path, why));
    else
      answer({}, QFileInfo(path).fileName() + QStringLiteral(" didn't answer the way Arcade GDX does. Choose "
                                                             "ArcadeGDX.exe, ArcadeGDX.sh or the .AppImage from its release."));
  };
  auto* timer = new QTimer(process);
  timer->setSingleShot(true);
  connect(timer, &QTimer::timeout, this, [finish] { finish(QStringLiteral("it didn't answer within a minute")); });
  connect(process, &QProcess::finished, this, [finish](int, QProcess::ExitStatus) { finish({}); });
  connect(process, &QProcess::errorOccurred, this, [process, finish](QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) finish(process->errorString());
  });
  timer->start(kCheckTimeoutMs);
  process->start();
}

void ArcadeGdx::play() { run(true); }
void ArcadeGdx::configure() { run(false); }

void ArcadeGdx::run(bool playing) {
  if (state_ != Ready) return;
  GameRun::Program program;
  program.id = kLogId;
  program.name = QStringLiteral("Arcade GDX");
  program.exe = program_.toStdString();
  program.args = arcade_gdx_args(playing ? ArcadeGdxAction::Play : ArcadeGdxAction::Config);
  program.unset_env = arcade_gdx_unset_env();
  program.game = false;         // it leaves OpenGP's settings, saves and sign-in alone
  program.on_launch = playing;  // its setup window comes and goes
  launcher_.start(program, this, [this](const GameProcess::Result& r) {
    if (!r.crashed && r.exit_code == 0) return;
    emit launcher_.message(QStringLiteral("Arcade GDX stopped with an error (exit code %1). What it printed is in "
                                          "logs/%2.log, in OpenGP's user folder.")
                               .arg(r.exit_code)
                               .arg(kLogId),
                           true);
  });
}

}  // namespace launcher

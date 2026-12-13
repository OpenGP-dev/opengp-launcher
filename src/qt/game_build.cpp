// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/game_build.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>

#ifndef _WIN32
#include <signal.h>
#include <unistd.h>
#endif

#include "core/source_build.h"

namespace launcher {

namespace {

const QString kCancelled = QStringLiteral("cancelled");  // the installer's error when it was stopped

QString qs(const std::string& s) { return QString::fromStdString(s); }
QString qs(const fs::path& p) { return QString::fromStdString(utf8(p)); }

// The CMake to build a source tree's games with: the one the launcher was
// built with, else one on PATH.
QString cmake_program() {
  const QString built_with = QStringLiteral(LAUNCHER_CMAKE);
  return QFileInfo::exists(built_with) ? built_with : QStringLiteral("cmake");
}

// The Ninja the launcher was built with, for a new build directory (the
// presets use Ninja), or "" to let CMake look for it.
std::string ninja_program() {
  const QFileInfo built_with(QStringLiteral(LAUNCHER_MAKE_PROGRAM));
  return built_with.exists() && built_with.baseName() == QLatin1String("ninja") ? built_with.filePath().toStdString()
                                                                                : std::string();
}

// Stops a CMake run and everything it started (Ninja, the compilers).
void stop_tree(QProcess* process) {
  if (process->state() == QProcess::NotRunning) return;
#ifdef _WIN32
  QProcess::execute(QStringLiteral("taskkill"),
                    {QStringLiteral("/T"), QStringLiteral("/F"), QStringLiteral("/PID"), QString::number(process->processId())});
#else
  ::kill(-static_cast<pid_t>(process->processId()), SIGTERM);  // its process group (see next_cmake_step)
#endif
}

}  // namespace

GameBuild::GameBuild(const Home& home, QObject* parent) : QObject(parent), home_(home) {}

GameBuild::~GameBuild() {
  cancel_ = true;
  if (cmake_) {
    cmake_->disconnect(this);
    stop_tree(cmake_);
    cmake_->waitForFinished(5000);
  }
  delete cmake_log_;
  if (thread_.joinable()) thread_.join();
}

void GameBuild::start(const Game& game, const QString& image) {
  if (!id_.isEmpty()) return;
  if (thread_.joinable()) thread_.join();
  cancel_ = false;
  id_ = qs(game.info.id);
  progress_ = -1;
  text_ = QStringLiteral("Getting ready");
  log_.clear();
  emit changed();
  emit progressChanged();
  if (home_.package) install(game, image);
  else build_from_source(game, image);
}

void GameBuild::stop() {
  if (id_.isEmpty()) return;
  cancel_ = true;
  if (cmake_) stop_tree(cmake_);
  // The installer cannot stop the compiler's download, nor a compile, once
  // it has started: say that Stop was taken.
  text_ = home_.package ? QStringLiteral("Stopping. A download or compile that has started finishes first.")
                        : QStringLiteral("Stopping");
  emit changed();
  emit progressChanged();
}

void GameBuild::install(const Game& game, const QString& image) {
  thread_ = std::thread([this, pkg = home_.pkg, info = game.info, image = image.toStdString()] {
    installer::Reporter report;
    report.line = [this](const std::string& line) {
      QMetaObject::invokeMethod(this, [this, line = qs(line)] {
        if (!cancel_) text_ = line;  // else it says the build is stopping
        log_ << line;
        emit progressChanged();
      }, Qt::QueuedConnection);
    };
    report.progress = [this](double fraction) {
      QMetaObject::invokeMethod(this, [this, fraction] {
        progress_ = fraction;
        emit progressChanged();
      }, Qt::QueuedConnection);
    };
    std::string cxx, error;
    installer::BuildOptions options;
    options.cancel = &cancel_;
    const bool ok = installer::find_compiler(pkg, "", report, &cxx, &error) &&
                    installer::install_game(pkg, info, image, cxx, options, report, &error);
    QMetaObject::invokeMethod(this, [this, ok, error = qs(error)] { finish(ok, error); }, Qt::QueuedConnection);
  });
}

void GameBuild::finish(bool ok, const QString& error) {
  cmake_steps_.clear();
  delete cmake_log_;
  cmake_log_ = nullptr;
  const Result result = ok ? Result::Built : error == kCancelled ? Result::Stopped : Result::Failed;
  // A failed install's lines and error, kept for the player (and a bug
  // report): the toast can show only so much.
  QString kept;
  if (result == Result::Failed && home_.package) {
    const fs::path dir = home_.user_dir / "logs";
    std::error_code ec;
    fs::create_directories(dir, ec);
    QFile f(qs(dir / ("install-" + id_.toStdString() + ".log")));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
      f.write((log_.join(QLatin1Char('\n')) + QStringLiteral("\n\n") + error + QLatin1Char('\n')).toUtf8());
      kept = QStringLiteral("\n\nThe install's output is in ") + QDir::toNativeSeparators(f.fileName()) + QLatin1Char('.');
    }
  }
  const QString id = std::exchange(id_, QString());
  progress_ = -1;
  text_.clear();
  emit changed();
  emit progressChanged();
  emit finished(id, result, error + kept);
}

void GameBuild::build_from_source(const Game& game, const QString& image) {
  const SourceBuild b = source_build(home_, game, cmake_program().toStdString(), ninja_program());
  cmake_steps_ = b.commands;
  cmake_partial_.clear();
  cmake_error_.clear();
  QDir().mkpath(qs(b.build_dir));
  cmake_log_ = new QFile(qs(b.build_dir / "launcher-build.log"));
  if (!cmake_log_->open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
    delete cmake_log_;
    cmake_log_ = nullptr;
  }
  line(QStringLiteral("Reading ") + image);

  thread_ = std::thread([this, home = home_, game, image = image.toStdString()] {
    std::string error;
    const bool ok = extract_dol(home, game, image, &error);
    QMetaObject::invokeMethod(this, [this, ok, error = qs(error)] {
      if (!ok) finish(false, error);
      else if (cancel_) finish(false, kCancelled);
      else next_cmake_step();
    }, Qt::QueuedConnection);
  });
}

void GameBuild::next_cmake_step() {
  if (cmake_steps_.empty()) {
    finish(true, {});
    return;
  }
  const std::vector<std::string> command = std::move(cmake_steps_.front());
  cmake_steps_.erase(cmake_steps_.begin());
  QStringList args;
  for (std::size_t i = 1; i < command.size(); ++i) args << qs(command[i]);
  const bool configure = args.value(0) != QLatin1String("--build");
  progress_ = -1;
  line(configure ? QStringLiteral("Configuring with CMake") : QStringLiteral("Building with CMake"));

  cmake_ = new QProcess(this);
  cmake_->setWorkingDirectory(qs(home_.dir));
  cmake_->setProcessChannelMode(QProcess::MergedChannels);
  // The tools beside CMake (Homebrew's, say) on PATH, for when the launcher
  // was not started from a shell.
  const QString program = qs(command[0]);
  if (QFileInfo(program).isAbsolute()) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("PATH"), QDir::toNativeSeparators(QFileInfo(program).absolutePath()) +
                                           QDir::listSeparator() + env.value(QStringLiteral("PATH")));
    cmake_->setProcessEnvironment(env);
  }
#ifndef _WIN32
  // In a process group of its own, so that Stop reaches the compilers too.
  cmake_->setChildProcessModifier([] { ::setpgid(0, 0); });
#endif
  connect(cmake_, &QProcess::readyRead, this, &GameBuild::cmake_output);
  connect(cmake_, &QProcess::finished, this, [this](int exit_code, QProcess::ExitStatus status) {
    cmake_output();
    if (!cmake_partial_.isEmpty()) line(std::exchange(cmake_partial_, QString()));
    cmake_->deleteLater();
    cmake_ = nullptr;
    if (cancel_) {
      finish(false, kCancelled);
    } else if (status != QProcess::NormalExit || exit_code != 0) {
      const QString log = cmake_log_ ? QDir::toNativeSeparators(cmake_log_->fileName()) : QString();
      finish(false, (cmake_error_.isEmpty() ? QStringLiteral("CMake stopped with an error.") : cmake_error_) +
                        (log.isEmpty() ? QString() : QStringLiteral(" (All of it is in ") + log + QStringLiteral(")")));
    } else {
      next_cmake_step();
    }
  });
  connect(cmake_, &QProcess::errorOccurred, this, [this, program](QProcess::ProcessError error) {
    if (error != QProcess::FailedToStart) return;  // the others end in finished()
    const QString why = cmake_->errorString();
    cmake_->deleteLater();
    cmake_ = nullptr;
    finish(false, QStringLiteral("Could not run CMake (") + program + QStringLiteral("): ") + why);
  });
  cmake_->start(program, args);
}

void GameBuild::cmake_output() {
  if (!cmake_) return;
  cmake_partial_ += QString::fromUtf8(cmake_->readAll());
  qsizetype end;
  while ((end = cmake_partial_.indexOf(QLatin1Char('\n'))) >= 0) {
    QString text = cmake_partial_.left(end);
    cmake_partial_.remove(0, end + 1);
    if (text.endsWith(QLatin1Char('\r'))) text.chop(1);
    if (!text.isEmpty()) line(text);
  }
}

void GameBuild::line(const QString& line) {
  if (cmake_log_) {
    cmake_log_->write(line.toUtf8() + '\n');
    cmake_log_->flush();
  }
  // The first error is the one to show (the compiler's, or Ninja's).
  if (cmake_error_.isEmpty() && line.contains(QLatin1String("error:"))) cmake_error_ = line.trimmed();
  const double fraction = ninja_progress(line.toStdString());
  if (fraction >= 0) progress_ = fraction;
  if (!cancel_) text_ = line;
  log_ << line;
  emit progressChanged();
}

}  // namespace launcher

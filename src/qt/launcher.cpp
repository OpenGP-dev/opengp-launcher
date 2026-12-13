// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/launcher.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QQmlEngine>

#include "core/dump_check.h"
#include "core/game_end.h"
#include "core/user_data.h"
#include "qt/art_maker.h"

namespace launcher {

namespace {

QString qs(const std::string& s) { return QString::fromStdString(s); }
QString qs(const fs::path& p) { return QString::fromStdString(utf8(p)); }

// A check's verdict as launcher.toml keeps it, and as QML sees it.
const char* verdict_name(DumpVerdict v) {
  switch (v) {
    case DumpVerdict::Good: return "good";
    case DumpVerdict::KnownBad: return "bad";
    default: return "unknown";
  }
}
int verdict_value(const std::string& name) {
  if (name == "good") return Launcher::DumpGood;
  if (name == "bad") return Launcher::DumpKnownBad;
  return Launcher::DumpUnknown;
}

Launcher::State state_value(GameState state) {
  switch (state) {
    case GameState::NoImage: return Launcher::NoImage;
    case GameState::NotBuilt: return Launcher::NotBuilt;
    case GameState::OutOfDate: return Launcher::OutOfDate;
    case GameState::Ready: return Launcher::Ready;
  }
  return Launcher::Checking;
}

}  // namespace

Launcher::Launcher(Home home, QString home_error, QString prefs_path, QObject* parent)
    : QObject(parent), home_(std::move(home)), home_error_(std::move(home_error)), prefs_path_(std::move(prefs_path)) {
  instance_ = this;
  std::string error;
  if (!load_prefs(prefs_path_.toStdString(), &prefs_, &error)) qWarning("%s", error.c_str());

  QList<GameList::Entry> entries;
  for (const Game& g : home_.games) {
    GameList::Entry e;
    e.id = qs(g.info.id);
    e.title = qs(g.info.title);
    e.shortTitle = qs(g.short_title);
    e.exe = qs(g.exe);
    e.state = e.activity = Checking;
    entries << e;
  }
  games_.reset(std::move(entries));
  current_ = std::max(0, row_of(qs(prefs_.game)));
  connect(&build_, &GameBuild::changed, this, [this] {
    update_activities();
    emit buildingChanged();
    emit progressChanged();  // stopping
    emit busyChanged();
  });
  connect(&build_, &GameBuild::progressChanged, this, &Launcher::progressChanged);
  connect(&build_, &GameBuild::finished, this, &Launcher::build_finished);
  connect(&verifier_, &ImageVerifier::changed, this, &Launcher::verifyChanged);
  connect(&verifier_, &ImageVerifier::finished, this, &Launcher::image_verified);
  connect(&run_, &GameRun::gameChanged, this, [this] {
    update_activities();
    emit runningChanged();
  });
  connect(&run_, &GameRun::runningChanged, this, &Launcher::busyChanged);
  connect(&run_, &GameRun::launched, this, [this] {
    if (prefs_.on_launch == OnLaunch::Minimize) emit minimizeRequested();
    else if (prefs_.on_launch == OnLaunch::Close) emit quitRequested();
  });
  refresh();
}

Launcher::~Launcher() {
  closing_ = true;
  for (std::thread* t : {&check_thread_, &art_thread_})
    if (t->joinable()) t->join();
  instance_ = nullptr;
}

Launcher* Launcher::create(QQmlEngine*, QJSEngine*) {
  QJSEngine::setObjectOwnership(instance_, QJSEngine::CppOwnership);
  return instance_;
}

void Launcher::save_prefs() {
  if (prefs_path_.isEmpty()) return;  // no OpenGP: nowhere to keep them
  std::string error;
  if (!launcher::save_prefs(prefs_path_.toStdString(), prefs_, &error)) emit message(qs(error), true);
}

int Launcher::row_of(const QString& id) const {
  for (int i = 0; i < games_.rowCount(); ++i)
    if (games_.at(i).id == id) return i;
  return -1;
}

void Launcher::setCurrentIndex(int index) {
  if (index == current_ || index < 0 || index >= games_.rowCount()) return;
  current_ = index;
  prefs_.game = games_.at(index).id.toStdString();
  save_prefs();
  emit currentChanged();
}

QString Launcher::currentId() const { return games_.rowCount() ? games_.at(current_).id : QString(); }
QString Launcher::homePath() const { return QDir::toNativeSeparators(qs(home_.dir)); }
QString Launcher::userPath() const { return QDir::toNativeSeparators(qs(home_.user_dir)); }
QString Launcher::launcherVersion() const { return QStringLiteral(LAUNCHER_VERSION); }
QString Launcher::openGPVersion() const {
  return home_.package && !home_.pkg.version.empty() ? qs(home_.pkg.version) : QStringLiteral(OPENGP_VERSION);
}

void Launcher::setOnLaunch(int value) {
  const auto on_launch = static_cast<OnLaunch>(std::clamp(value, 0, 2));
  if (on_launch == prefs_.on_launch) return;
  prefs_.on_launch = on_launch;
  save_prefs();
  emit prefsChanged();
}

// ---- Looking at the games ----

void Launcher::refresh() {
  if (checking_) {
    check_again_ = true;
    return;
  }
  if (check_thread_.joinable()) check_thread_.join();
  checking_ = true;
  emit checkingChanged();
  const int generation = ++generation_;
  check_thread_ = std::thread([this, generation, home = home_] {
    std::vector<std::string> skipped;
    auto statuses = check_games(home, &skipped);
    QStringList skipped_lines;
    for (const std::string& line : skipped) skipped_lines << qs(line);
    QMetaObject::invokeMethod(this, [this, generation, statuses = std::move(statuses), skipped_lines] {
      apply_statuses(generation, statuses, skipped_lines);
    }, Qt::QueuedConnection);
  });
}

void Launcher::apply_statuses(int generation, const std::vector<GameStatus>& statuses, const QStringList& skipped) {
  checking_ = false;
  if (generation == generation_) {
    skipped_images_ = skipped;
    for (int i = 0; i < games_.rowCount() && i < static_cast<int>(statuses.size()); ++i) {
      GameList::Entry e = games_.at(i);
      e.state = state_value(statuses[i].state);
      e.image = qs(statuses[i].image);
      e.image_note = qs(statuses[i].note);
      const GameArt art = existing_art(qs(home_.user_dir / "art" / e.id.toStdString()), e.image);
      e.logo = art.logo, e.tile = art.tile, e.heroes = art.heroes;
      const ImageCheck* check = current_check(e.id, e.image);
      e.dump_check = check ? verdict_value(check->verdict) : NotChecked;
      e.dump_name = check ? qs(check->dump) : QString();
      e.dump_note = check ? qs(check->note) : QString();
      update_game(i, e);
    }
    verify_next();
  }
  // After the games' states, so that whoever waited for the check sees them.
  emit checkingChanged();
  if (generation == generation_) make_missing_art();
  if (check_again_) {
    check_again_ = false;
    refresh();
  }
}

void Launcher::make_missing_art() {
  if (art_running_) return;
  struct Job {
    QString id, image, dir;
  };
  std::vector<Job> jobs;
  for (int i = 0; i < games_.rowCount(); ++i) {
    const GameList::Entry& e = games_.at(i);
    const QString dir = qs(home_.user_dir / "art" / e.id.toStdString());
    if (!e.image.isEmpty() && !art_failed_.count(e.image.toStdString()) && !existing_art(dir, e.image).current)
      jobs.push_back({e.id, e.image, dir});
  }
  if (jobs.empty()) return;
  if (art_thread_.joinable()) art_thread_.join();
  art_running_ = true;
  art_thread_ = std::thread([this, jobs = std::move(jobs)] {
    std::vector<std::string> failed;
    for (const Job& job : jobs) {
      if (closing_) break;
      QString error;
      if (!make_art(job.image, job.id, job.dir, &error)) {
        qWarning("pictures for %s: %s", qPrintable(job.id), qPrintable(error));
        failed.push_back(job.image.toStdString());
      }
    }
    QMetaObject::invokeMethod(this, [this, failed] {
      art_running_ = false;
      // Not again (each try looks at the games again, which makes more tries).
      art_failed_.insert(failed.begin(), failed.end());
      refresh();
    }, Qt::QueuedConnection);
  });
}

// ---- Playing ----

bool Launcher::start(const GameRun::Program& program, QObject* context, GameRun::Ended ended) {
  QString error;
  if (!build_.id().isEmpty()) error = QStringLiteral("A game is being built. Wait for it, or stop it, first.");
  else if (run_.start(program, context, std::move(ended), &error)) return true;
  emit message(error, true);
  return false;
}

void Launcher::play(int index, bool testMenu, bool gameLog) {
  if (index < 0 || index >= games_.rowCount()) return;
  const GameList::Entry& e = games_.at(index);
  const Game* game = home_.game(e.id.toStdString());
  if (!game) return;
  GameRun::Program program;
  program.id = e.id;
  program.name = e.title;
  program.exe = utf8(game->exe);
  // --status 0: no status reports in the log, so that its last line says why
  // a game stopped.
  program.args = {"--user-dir", utf8(home_.user_dir), "--status", "0"};
  if (testMenu) program.args.push_back("--test-menu");
  if (gameLog) program.args.push_back("--game-log");
  const fs::file_time_type started = fs::file_time_type::clock::now();
  start(program, this, [this, id = e.id, started](const GameProcess::Result& r) { game_ended(id, r, started); });
}

void Launcher::game_ended(const QString& id, const GameProcess::Result& result, fs::file_time_type started) {
  const int row = row_of(id);
  const QString title = row >= 0 ? games_.at(row).title : id;
  // Why it could not start, a crash or a hang (and where the report is), and
  // what the game could no longer show in its window.
  const GameEnd end = game_end(title.toStdString(), result.exit_code, result.crashed,
                               log_path(home_.user_dir, id.toStdString()), home_.user_dir, started);
  if (end.error) {
    emit raiseRequested();  // with "On launch: Minimize", the launcher is out of sight
    emit message(qs(end.text), true);
  }
}

// ---- Disc images and builds ----

void Launcher::addImage(const QUrl& file) {
  const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
  std::string id, error;
  const bool ok = add_image(home_, path.toStdString(), &id, &error);
  // The game the image is of, else the one chosen.
  const int row = id.empty() ? current_ : row_of(qs(id));
  setCurrentIndex(row);
  if (!ok) {
    // On the game's page too, until dismissed: the message goes after a while.
    set_image_error(row, qs(error));
    emit message(qs(error), true);
    return;
  }
  set_image_error(row, {});
  if (row >= 0) {
    // New pictures for the new image.
    QDir(qs(home_.user_dir / "art" / id)).removeRecursively();
    art_failed_.clear();
    emit message(games_.at(row).title + QStringLiteral(": disc image added."), false);
  }
  refresh();
}

void Launcher::dismissImageError(int index) { set_image_error(index, {}); }

void Launcher::set_image_error(int row, const QString& error) {
  if (row < 0 || row >= games_.rowCount() || games_.at(row).image_error == error) return;
  GameList::Entry e = games_.at(row);
  e.image_error = error;
  update_game(row, e);
}

int Launcher::activity_of(const GameList::Entry& entry) const {
  if (build_.id() == entry.id) return build_.stopping() ? Stopping : Building;
  return run_.game() == entry.id ? Playing : entry.state;
}

void Launcher::update_game(int row, GameList::Entry entry) {
  entry.activity = activity_of(entry);
  games_.update(row, entry);
}

void Launcher::update_activities() {
  for (int i = 0; i < games_.rowCount(); ++i)
    if (games_.at(i).activity != activity_of(games_.at(i))) update_game(i, games_.at(i));
}

void Launcher::build(int index) {
  if (index < 0 || index >= games_.rowCount() || busy()) return;
  const GameList::Entry& e = games_.at(index);
  if (e.image.isEmpty()) return;
  if (const Game* game = home_.game(e.id.toStdString())) build_.start(*game, e.image);
}

void Launcher::cancelBuild() { build_.stop(); }

void Launcher::build_finished(const QString& id, GameBuild::Result result, const QString& error) {
  const int row = row_of(id);
  const QString title = row >= 0 ? games_.at(row).title : id;
  switch (result) {
    case GameBuild::Result::Built: emit message(title + QStringLiteral(" is ready to play."), false); break;
    case GameBuild::Result::Stopped:
      emit message(QStringLiteral("Stopped building ") + title + QStringLiteral("."), false);
      break;
    case GameBuild::Result::Failed:
      emit message(QStringLiteral("Could not build ") + title + QStringLiteral(": ") + error, true);
      break;
  }
  refresh();
}

void Launcher::removeBuild(int index) {
  if (!home_.package || index < 0 || index >= games_.rowCount() || busy()) return;
  const GameList::Entry& e = games_.at(index);
  if (!QFile::remove(e.exe)) {
    emit message(QStringLiteral("Could not remove ") + QDir::toNativeSeparators(e.exe), true);
    return;
  }
  emit message(e.title + QStringLiteral(" removed. Build it again from its disc image to play."), false);
  refresh();
}

// ---- Checking disc images ----

const ImageCheck* Launcher::current_check(const QString& id, const QString& image) const {
  const auto it = prefs_.image_checks.find(id.toStdString());
  if (image.isEmpty() || it == prefs_.image_checks.end() || it->second.image != image.toStdString()) return nullptr;
  std::int64_t size = 0, modified = 0;
  if (!image_stamp(it->second.image, &size, &modified) || size != it->second.size || modified != it->second.modified)
    return nullptr;
  return &it->second;
}

void Launcher::verify_next() {
  if (!verifier_.id().isEmpty()) return;
  for (int i = 0; i < games_.rowCount(); ++i) {
    const GameList::Entry& e = games_.at(i);
    const std::string image = e.image.toStdString();
    if (image.empty() || e.dump_check != NotChecked || verify_failed_.count(image)) continue;
    verifier_.start(e.id, image);
    return;
  }
}

void Launcher::image_verified(const ImageVerifier::Outcome& o) {
  const int row = row_of(o.id);
  if (!o.ok) {
    verify_failed_.insert(o.image);
    qWarning("checking %s: %s", o.image.c_str(), o.error.c_str());
  } else {
    prefs_.image_checks[o.id.toStdString()] = {o.image,      o.size,       o.modified,
                                               verdict_name(o.check.verdict), o.check.dump, o.check.note};
    save_prefs();
    if (row >= 0 && games_.at(row).image.toStdString() == o.image) {
      GameList::Entry e = games_.at(row);
      e.dump_check = verdict_value(verdict_name(o.check.verdict));
      e.dump_name = qs(o.check.dump);
      e.dump_note = qs(o.check.note);
      update_game(row, e);
      if (o.check.verdict != DumpVerdict::Good)
        emit message(e.title + QStringLiteral(": Disc image is not a known good dump. ") + qs(o.check.note), true);
    }
  }
  verify_next();
}

void Launcher::checkImage(int index) {
  if (index < 0 || index >= games_.rowCount() || !verifier_.id().isEmpty()) return;
  GameList::Entry e = games_.at(index);
  if (e.image.isEmpty()) return;
  prefs_.image_checks.erase(e.id.toStdString());
  verify_failed_.erase(e.image.toStdString());
  e.dump_check = NotChecked;
  e.dump_name.clear();
  e.dump_note.clear();
  update_game(index, e);
  verify_next();
}

// ---- Folders and links ----

void Launcher::openFolder(const QString& which) {
  if (which == QLatin1String("image")) {
    const QString image = games_.rowCount() ? games_.at(current_).image : QString();
    if (image.isEmpty()) return;
#ifdef _WIN32
    QProcess::startDetached(QStringLiteral("explorer.exe"),
                            {QStringLiteral("/select,") + QDir::toNativeSeparators(image)});
#elif defined(__APPLE__)
    QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), image});
#else
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(image).absolutePath()));
#endif
    return;
  }
  fs::path dir = home_.user_dir;
  if (which == QLatin1String("home")) dir = home_.dir;
  else if (which == QLatin1String("screenshots")) dir /= "screenshots";
  else if (which == QLatin1String("logs")) dir /= "logs";
  else if (which == QLatin1String("iso")) dir = home_.dir / "ISO";
  else if (which == QLatin1String("backups")) dir /= "backups";
  std::error_code ec;
  fs::create_directories(dir, ec);
  QDesktopServices::openUrl(QUrl::fromLocalFile(qs(dir)));
}

void Launcher::openLink(const QString& url) {
  const QUrl u(url);
  if (u.scheme() == QLatin1String("https")) QDesktopServices::openUrl(u);
}

}  // namespace launcher

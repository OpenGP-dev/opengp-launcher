// SPDX-License-Identifier: GPL-3.0-or-later
//
// The updater (src/qt/updater.h) in a stand-in for an installed package, with
// GitHub's answers and the packages read from files: which release it offers,
// with beta builds and without, and installing a beta and going back from it.
// core/update.h's choosing and moving files are tested in test_core.cpp.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <memory>

#include "core/update.h"
#include "qt/launcher.h"
#include "qt/updater.h"

using namespace launcher;

namespace {

QString qs(const fs::path& p) { return QString::fromStdString(utf8(p)); }

void write(const fs::path& path, const std::string& text) {
  fs::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << text;
}

std::string read(const fs::path& path) {
  std::ifstream f(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}

// Lets the updater's events through until `done`, for ten seconds at most.
bool wait_for(const std::function<bool()>& done) {
  QElapsedTimer waited;
  waited.start();
  while (!done() && waited.elapsed() < 10000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  return done();
}

// Lets what has been asked of the "network" (files) come in.
void settle() {
  bool over = false;
  QTimer::singleShot(150, [&] { over = true; });
  wait_for([&] { return over; });
}

// An OpenGP package's files, enough of them for the launcher.
void write_package(const fs::path& dir, const std::string& version) {
  write(dir / "sdk" / "package.toml", "version = \"" + version + "\"\ngames = [\"mkgp2\"]\n");
  write(dir / "sdk" / "games" / "mkgp2" / "game.toml",
        "id = \"GGPE02\"\ntitle = \"Mario Kart Arcade GP 2\"\nexecutable = \"opengp-mkgp2\"\n");
}

// A release's package for this computer, whose launcher says `launcher_says`.
QJsonObject asset(const fs::path& dir, const std::string& version, const std::string& launcher_says) {
  const fs::path package = dir / version / "OpenGP-linux-x64";
  const std::string name = "OpenGP-" + version + package_suffix();
  write_package(package, version);
  write(package / "OpenGP", "#!/bin/sh\necho '" + launcher_says + "'\n");
  fs::permissions(package / "OpenGP", fs::perms::owner_all);
  const std::string tar = "tar -czf '" + utf8(dir / name) + "' -C '" + utf8(dir / version) + "' OpenGP-linux-x64";
  REQUIRE(std::system(tar.c_str()) == 0);
  const std::string bytes = read(dir / name);
  const QByteArray hash = QCryptographicHash::hash(QByteArrayView(bytes.data(), static_cast<qsizetype>(bytes.size())),
                                                   QCryptographicHash::Sha256);
  return {{"name", QString::fromStdString(name)},
          {"browser_download_url", QUrl::fromLocalFile(qs(dir / name)).toString()},
          {"digest", QStringLiteral("sha256:") + QString::fromLatin1(hash.toHex())},
          {"size", static_cast<qint64>(bytes.size())}};
}

QJsonObject release(const QString& tag, const QJsonArray& assets, bool prerelease = false, bool draft = false) {
  return {{"tag_name", tag},
          {"html_url", QStringLiteral("https://github.com/OpenGP-dev/test/releases/tag/") + tag},
          {"prerelease", prerelease},
          {"draft", draft},
          {"assets", assets}};
}

// A folder with GitHub's answers, the packages in them, and an installed
// OpenGP whose launcher is this program.
struct Fixture {
  fs::path root = path_from_url(LAUNCHER_RELEASES_URL).parent_path();
  fs::path home = root / "OpenGP";
  QStringList messages;
  std::unique_ptr<Launcher> launcher;
  std::unique_ptr<Updater> updater;

  explicit Fixture(const std::string& version) {
    fs::remove_all(root);
    write_package(home, version);
    fs::create_symlink(path_from(QCoreApplication::applicationFilePath()), home / "OpenGP");
    latest(release("v1.1.2", {asset(root, "1.1.2", "OpenGP Launcher 1.1.2 (OpenGP 1.1.2)")}));
    betas({release("v1.1.2.1", {asset(root, "1.1.2.1", "OpenGP Launcher 9.8.7 (OpenGP 1.1.2.1)")}, true)});
    open();
  }
  ~Fixture() {
    updater.reset();
    launcher.reset();
    std::error_code ec;
    fs::remove_all(root, ec);
  }

  static fs::path path_from(const QString& s) { return fs::path(s.toStdString()); }
  static fs::path path_from_url(const char* url) { return path_from(QUrl(QString::fromUtf8(url)).toLocalFile()); }

  void latest(const QJsonObject& json) { write(path_from_url(LAUNCHER_RELEASES_URL), QJsonDocument(json).toJson().toStdString()); }
  void betas(const QJsonArray& json) { write(path_from_url(LAUNCHER_BETAS_URL), QJsonDocument(json).toJson().toStdString()); }

  // Opens the launcher (again, as after an update) and looks for updates.
  void open() {
    updater.reset();
    launcher.reset();
    Home opened;
    std::string error;
    REQUIRE_MESSAGE(open_home(home, {}, &opened, &error), error);
    fs::create_directories(opened.user_dir);
    const QString prefs = qs(opened.user_dir / "launcher.toml");
    launcher = std::make_unique<Launcher>(std::move(opened), QString(), prefs);
    QObject::connect(launcher.get(), &Launcher::message, launcher.get(),
                     [this](const QString& text) { messages << text; });
    updater = std::make_unique<Updater>(nullptr);
    look();
  }
  void look() {
    updater->check();
    settle();
  }
  // Installs what is offered: true once the launcher would close and the new one open.
  bool install() {
    bool quit = false;
    messages.clear();
    const auto heard = QObject::connect(launcher.get(), &Launcher::quitRequested, launcher.get(), [&] { quit = true; });
    updater->install();
    wait_for([&] { return quit || updater->state() == Updater::Idle; });
    QObject::disconnect(heard);
    return quit;
  }
};

}  // namespace

TEST_CASE("betas are offered once turned on, installed, and gone back from") {
  Fixture f("1.1.2");
  CHECK(f.updater->name().isEmpty());  // up to date, and nothing said of the beta
  CHECK_FALSE(f.updater->betas());

  f.updater->setBetas(true);
  REQUIRE(wait_for([&] { return !f.updater->name().isEmpty(); }));
  CHECK(f.updater->name() == "OpenGP 1.1.2.1 beta");
  CHECK(f.updater->beta());
  CHECK_FALSE(f.updater->goingBack());
  CHECK(f.updater->rebuilds());
  CHECK(f.updater->canInstall());
  CHECK(f.updater->page() == "https://github.com/OpenGP-dev/test/releases/tag/v1.1.2.1");

  write(f.home / "user" / "cards" / "Card 1.bin", "the player's card");
  REQUIRE_MESSAGE(f.install(), f.messages.join('\n').toStdString());
  CHECK(read(f.home / "sdk" / "package.toml").find("1.1.2.1") != std::string::npos);
  CHECK(read(f.home / "OpenGP").find("9.8.7") != std::string::npos);  // the beta's launcher
  CHECK(read(f.home / "user" / "cards" / "Card 1.bin") == "the player's card");

  // The beta's launcher (this program again): the setting is kept, and there is nothing newer.
  fs::remove(f.home / "OpenGP");
  fs::create_symlink(Fixture::path_from(QCoreApplication::applicationFilePath()), f.home / "OpenGP");
  f.messages.clear();
  f.open();
  CHECK(f.messages.join('\n').startsWith("OpenGP is updated to 1.1.2.1."));
  CHECK(f.updater->betas());
  CHECK(f.updater->name().isEmpty());
  CHECK(wait_for([&] { return !fs::exists(update_dir(f.home)); }));  // the old files go

  // Turned off: the way back, which is no newer release.
  f.updater->setBetas(false);
  CHECK(f.updater->name() == "OpenGP 1.1.2");
  CHECK(f.updater->goingBack());
  CHECK_FALSE(f.updater->beta());
  CHECK(f.updater->rebuilds());
  REQUIRE_MESSAGE(f.install(), f.messages.join('\n').toStdString());
  CHECK(read(f.home / "sdk" / "package.toml").find("\"1.1.2\"") != std::string::npos);
  fs::remove(f.home / "OpenGP");
  fs::create_symlink(Fixture::path_from(QCoreApplication::applicationFilePath()), f.home / "OpenGP");
  f.messages.clear();
  f.open();
  CHECK(f.messages.join('\n').startsWith("OpenGP is back to 1.1.2."));
  CHECK(f.updater->name().isEmpty());
}

TEST_CASE("a beta gives way to the next release, with betas on or off") {
  Fixture f("1.1.2.1");
  CHECK(f.updater->goingBack());
  f.latest(release("v1.1.3", {asset(f.root, "1.1.3", "OpenGP Launcher 1.1.3 (OpenGP 1.1.3)")}));
  for (const bool betas : {false, true}) {
    f.updater->setBetas(betas);
    f.look();
    CHECK(f.updater->name() == "OpenGP 1.1.3");
    CHECK_FALSE(f.updater->goingBack());
    CHECK_FALSE(f.updater->beta());
  }
  // But not to an older launcher's word: the release's launcher must be the one it says.
  f.latest(release("v1.1.3", {asset(f.root, "1.1.3", "OpenGP Launcher 1.1.1 (OpenGP 1.1.3)")}));
  f.look();
  CHECK_FALSE(f.install());
  CHECK(f.messages.join('\n').contains("the new launcher doesn't start on this computer"));
  CHECK(read(f.home / "sdk" / "package.toml").find("1.1.2.1") != std::string::npos);
}

TEST_CASE("only published pre-releases with this computer's package count, the newest of them") {
  Fixture f("1.1.2");
  const auto beta = [&](const char* version) {
    return QJsonArray{asset(f.root, version, "OpenGP Launcher 1.1.2 (OpenGP " + std::string(version) + ")")};
  };
  QJsonObject no_digest = beta("1.1.2.4").at(0).toObject();
  f.betas({release("v1.1.2.9", beta("1.1.2.9"), true, true),   // a draft
           release("v1.1.2.8", beta("1.1.2.8"), false),        // not marked as a pre-release
           release("v1.1.2.7", {}, true),                      // no package yet
           release("v1.1.2.6", beta("1.1.2.5"), true),         // another version's package
           release("v1.1.2-rc1", beta("1.1.2.5"), true),
           release("v1.1.2.2", beta("1.1.2.2"), true),
           release("v1.1.2.3", beta("1.1.2.3"), true),         // the one, in no order
           release("v1.1.2.1", beta("1.1.2.1"), true),
           release("v1.1.2", beta("1.1.2"), false)});
  f.updater->setBetas(true);
  settle();
  CHECK(f.updater->name() == "OpenGP 1.1.2.3 beta");
  CHECK(f.updater->canInstall());

  // Without GitHub's SHA-256 of it: only its page.
  no_digest.remove("digest");
  f.betas({release("v1.1.2.4", {no_digest}, true)});
  f.look();
  CHECK(f.updater->name() == "OpenGP 1.1.2.4 beta");
  CHECK_FALSE(f.updater->canInstall());

  // Withdrawn.
  f.betas({});
  f.look();
  CHECK(f.updater->name().isEmpty());
}

TEST_CASE("one answer that fails doesn't lose the other") {
  Fixture f("1.1.2");
  f.latest(release("v1.1.3", {asset(f.root, "1.1.3", "OpenGP Launcher 1.1.3 (OpenGP 1.1.3)")}));
  fs::remove(Fixture::path_from_url(LAUNCHER_BETAS_URL));
  f.updater->setBetas(true);
  settle();
  CHECK(f.updater->name() == "OpenGP 1.1.3");

  f.betas({release("v1.1.3.1", {asset(f.root, "1.1.3.1", "OpenGP Launcher 1.1.3 (OpenGP 1.1.3.1)")}, true)});
  write(Fixture::path_from_url(LAUNCHER_RELEASES_URL), "not JSON");
  f.look();
  CHECK(f.updater->name() == "OpenGP 1.1.3.1 beta");
  // And what was heard before stays.
  f.updater->setBetas(false);
  CHECK(f.updater->name() == "OpenGP 1.1.3");
}

TEST_CASE("what is being installed doesn't change until that ends") {
  Fixture f("1.1.2");
  f.updater->setBetas(true);
  REQUIRE(wait_for([&] { return f.updater->beta(); }));
  f.updater->install();
  REQUIRE(f.updater->state() != Updater::Idle);
  f.updater->setBetas(false);
  CHECK(f.updater->name() == "OpenGP 1.1.2.1 beta");
  f.updater->cancel();
  CHECK(f.updater->state() == Updater::Idle);
  CHECK(f.updater->name().isEmpty());  // turned off meanwhile
  CHECK_FALSE(fs::exists(update_dir(f.home)));
}

TEST_CASE("a beta whose launcher is another OpenGP's isn't installed") {
  Fixture f("1.1.2");
  f.betas({release("v1.1.2.1", {asset(f.root, "1.1.2.1", "OpenGP Launcher 1.1.2 (OpenGP 1.1.2)")}, true)});
  f.updater->setBetas(true);
  REQUIRE(wait_for([&] { return f.updater->beta(); }));
  CHECK_FALSE(f.install());
  CHECK(f.messages.join('\n').startsWith("Could not update to OpenGP 1.1.2.1 beta: "));
  CHECK(f.updater->name() == "OpenGP 1.1.2.1 beta");  // offered still
  CHECK(read(f.home / "sdk" / "package.toml").find("\"1.1.2\"") != std::string::npos);
  CHECK_FALSE(fs::exists(update_dir(f.home)));
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  return doctest::Context(argc, argv).run();
}

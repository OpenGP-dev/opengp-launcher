// SPDX-License-Identifier: GPL-3.0-or-later
//
// Building a source tree's game (qt/game_build.h), with a stand-in for CMake
// (fake_cmake.cpp): how a build goes, how it fails, and stopping one.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QStringList>
#include <fstream>
#include <functional>
#include <sstream>

#include "disc/sha1.h"
#include "qt/game_build.h"

using namespace launcher;

namespace {

void write(const fs::path& path, const std::string& text) {
  fs::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << text;
}

std::string read(const fs::path& path) {
  std::ifstream f(path, std::ios::binary);
  std::stringstream s;
  s << f.rdbuf();
  return s.str();
}

// A source tree with GP 2 in it, and a disc image of the release it supports.
struct SourceTree {
  fs::path dir;
  Home home;
  QString image;
  explicit SourceTree(const char* name) : dir(fs::temp_directory_path() / name) {
    fs::remove_all(dir);
    // A disc image: the header (ID, GameCube magic word, where main.dol is),
    // then a main.dol of just its 0x100-byte header (no sections).
    std::string disc(0x440 + 0x100, '\0');
    disc.replace(0, 6, "GGPE02");
    disc.replace(0x1C, 4, "\xC2\x33\x9F\x3D");
    disc.replace(0x420, 4, std::string("\0\0\x04\x40", 4));
    const std::string dol = disc.substr(0x440);
    write(dir / "game.iso", disc);
    image = QString::fromStdString(utf8(dir / "game.iso"));
    write(dir / "src" / "games" / "mkgp2" / "game.toml",
          "id = \"GGPE02\"\ntitle = \"Mario Kart Arcade GP 2\"\nexecutable = \"opengp-mkgp2\"\ndol_sha1 = \"" +
              disc::to_hex(disc::sha1(dol.data(), dol.size())) + "\"\n");
    std::string error;
    REQUIRE_MESSAGE(open_home(dir / "src", {}, &home, &error), error);
  }
  ~SourceTree() {
    std::error_code ec;
    fs::remove_all(dir, ec);
  }
  std::string cmake_log() const { return read(home.games[0].exe.parent_path().parent_path().parent_path() / "launcher-build.log"); }
};

// Lets the launcher's events through until `done`, for twenty seconds at most.
bool wait_for(const std::function<bool()>& done) {
  QElapsedTimer waited;
  waited.start();
  while (!done() && waited.elapsed() < 20000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  return done();
}

// What a build said while it ran, and how it ended.
struct Heard {
  QStringList texts;  // each new text()
  double most = -1;   // the furthest progress()
  int finished = 0;
  QString id, error;
  GameBuild::Result result = GameBuild::Result::Failed;
  explicit Heard(GameBuild& build) {
    QObject::connect(&build, &GameBuild::progressChanged, &build, [this, &build] {
      if (texts.isEmpty() || texts.last() != build.text()) texts << build.text();
      most = std::max(most, build.progress());
    });
    QObject::connect(&build, &GameBuild::finished, &build,
                     [this, &build](const QString& game, GameBuild::Result how, const QString& why) {
                       CHECK(build.id().isEmpty());  // already over when the launcher is told
                       ++finished;
                       id = game;
                       result = how;
                       error = why;
                     });
  }
};

}  // namespace

TEST_CASE("a source tree's game is built by CMake's steps, with what they print as the progress") {
  SourceTree tree("opengp_launcher_build_ok");
  qputenv("FAKE_CMAKE", "ok");
  GameBuild build(tree.home);
  Heard heard(build);
  build.start(tree.home.games[0], tree.image);
  CHECK(build.id() == QStringLiteral("GGPE02"));
  CHECK_FALSE(build.stopping());
  REQUIRE(wait_for([&] { return heard.finished > 0; }));
  CHECK(heard.finished == 1);
  CHECK(heard.id == QStringLiteral("GGPE02"));
  CHECK(heard.result == GameBuild::Result::Built);
  CHECK(heard.error.isEmpty());
  CHECK(heard.texts.contains(QStringLiteral("Configuring with CMake")));
  CHECK(heard.texts.contains(QStringLiteral("Building with CMake")));
  CHECK(heard.texts.contains(QStringLiteral("[2/2] Linking CXX executable game")));
  CHECK(heard.most == doctest::Approx(1.0));
  CHECK(build.text().isEmpty());
  CHECK(build.progress() < 0);
  // The game's main.dol for the build, and everything CMake printed.
  CHECK(fs::exists(tree.home.dir / "orig" / "GGPE02" / "sys" / "main.dol"));
  const std::string log = tree.cmake_log();
  CHECK(log.find("Configuring with CMake\n[1/2] Building CXX object main.cpp.o\n") != std::string::npos);
  CHECK(log.find("Building with CMake\n") != std::string::npos);
}

TEST_CASE("a build that fails says the first error, and where the rest is") {
  SourceTree tree("opengp_launcher_build_fail");
  qputenv("FAKE_CMAKE", "fail");
  GameBuild build(tree.home);
  Heard heard(build);
  build.start(tree.home.games[0], tree.image);
  REQUIRE(wait_for([&] { return heard.finished > 0; }));
  CHECK(heard.result == GameBuild::Result::Failed);
  CHECK(heard.error.startsWith(QStringLiteral("main.cpp:1:1: error: no such thing (All of it is in ")));
  CHECK(heard.error.endsWith(QStringLiteral("launcher-build.log)")));
  CHECK(tree.cmake_log().find("ninja: build stopped\n") != std::string::npos);
  CHECK_FALSE(heard.texts.contains(QStringLiteral("Building with CMake")));  // the second step never ran

  // An image that isn't the game's: nothing is built.
  Heard again(build);
  write(tree.dir / "other.iso", std::string(0x1000, '\0'));
  build.start(tree.home.games[0], QString::fromStdString(utf8(tree.dir / "other.iso")));
  REQUIRE(wait_for([&] { return again.finished > 0; }));
  CHECK(again.result == GameBuild::Result::Failed);
  CHECK_FALSE(again.error.isEmpty());
  CHECK_FALSE(again.texts.contains(QStringLiteral("Configuring with CMake")));
}

TEST_CASE("a build that is stopped ends as stopped, and the next one is not") {
  SourceTree tree("opengp_launcher_build_stop");
  qputenv("FAKE_CMAKE", "slow");
  GameBuild build(tree.home);
  Heard heard(build);
  build.start(tree.home.games[0], tree.image);
  REQUIRE(wait_for([&] { return build.text() == QStringLiteral("slow"); }));
  build.stop();
  CHECK(build.stopping());
  CHECK(build.text() == QStringLiteral("Stopping"));
  build.start(tree.home.games[0], tree.image);  // not while one is ending
  REQUIRE(wait_for([&] { return heard.finished > 0; }));
  CHECK(heard.finished == 1);
  CHECK(heard.result == GameBuild::Result::Stopped);
  CHECK_FALSE(build.stopping());
  CHECK(heard.texts.last().isEmpty());
  CHECK_FALSE(heard.texts.contains(QStringLiteral("Building with CMake")));

  qputenv("FAKE_CMAKE", "ok");
  Heard again(build);
  build.start(tree.home.games[0], tree.image);
  REQUIRE(wait_for([&] { return again.finished > 0; }));
  CHECK(again.result == GameBuild::Result::Built);
}

TEST_CASE("a build still going when the launcher closes is stopped") {
  SourceTree tree("opengp_launcher_build_close");
  qputenv("FAKE_CMAKE", "slow");
  QElapsedTimer closing;
  {
    GameBuild build(tree.home);
    build.start(tree.home.games[0], tree.image);
    REQUIRE(wait_for([&] { return build.text() == QStringLiteral("slow"); }));
    closing.start();
  }
  CHECK(closing.elapsed() < 5000);  // not CMake's two minutes
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  return doctest::Context(argc, argv).run();
}

// SPDX-License-Identifier: GPL-3.0-or-later
//
// What is running (qt/game_run.h): one program at a time, what the launcher
// is told about it, and a game that something else started.

#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QStringList>
#include <filesystem>
#include <functional>

#include "app/paths.h"
#include "qt/game_run.h"

using namespace launcher;

namespace {

// A user folder for one test, and a home with GP 2 in it.
struct TestHome {
  Home home;
  explicit TestHome(const char* name) {
    home.dir = fs::temp_directory_path() / name;
    home.user_dir = home.dir / "user";
    fs::remove_all(home.dir);
    fs::create_directories(home.user_dir);
    Game game;
    game.info.id = "GGPE02";
    home.games.push_back(game);
  }
  ~TestHome() {
    std::error_code ec;
    fs::remove_all(home.dir, ec);
  }
};

// Lets the launcher's events through until `done`, for ten seconds at most.
bool wait_for(const std::function<bool()>& done) {
  QElapsedTimer waited;
  waited.start();
  while (!done() && waited.elapsed() < 10000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
  return done();
}

// What a GameRun said, in order: "running", "stopped", "game <id>", "no game", "launched".
struct Heard {
  QStringList lines;
  explicit Heard(GameRun& run) {
    QObject::connect(&run, &GameRun::runningChanged, &run,
                     [this, &run] { lines << QString::fromLatin1(run.running() ? "running" : "stopped"); });
    QObject::connect(&run, &GameRun::gameChanged, &run, [this, &run] {
      lines << (run.game().isEmpty() ? QStringLiteral("no game") : QStringLiteral("game ") + run.game());
    });
    QObject::connect(&run, &GameRun::launched, &run, [this] { lines << QStringLiteral("launched"); });
  }
};

GameRun::Program fake_game(int exit_code) {
  GameRun::Program program;
  program.id = QStringLiteral("GGPE02");
  program.name = QStringLiteral("Mario Kart Arcade GP 2");
  program.exe = FAKE_GAME;
  program.args = {"--exit", std::to_string(exit_code)};
  return program;
}

}  // namespace

TEST_CASE("a game the launcher starts: one at a time, and the launcher is told when it ends") {
  TestHome dir("opengp_launcher_run_game");
  GameRun run(dir.home);
  Heard heard(run);
  QObject context;
  QString error;
  int ended = 0, exit_code = -1;
  REQUIRE_MESSAGE(run.start(fake_game(3), &context, [&](const GameProcess::Result& r) {
    ++ended;
    exit_code = r.exit_code;
    CHECK_FALSE(run.running());  // already over when the launcher is told
  }, &error), error.toStdString());
  CHECK(run.running());
  CHECK(run.game() == QStringLiteral("GGPE02"));
  CHECK(run.started_here(QStringLiteral("GGPE02")));
  CHECK(heard.lines == QStringList{"running", "game GGPE02", "launched"});

  // Nothing else while it runs.
  CHECK_FALSE(run.start(fake_game(0), &context, [&](const GameProcess::Result&) { ++ended; }, &error));
  CHECK(error == QStringLiteral("Close the game that's running first."));

  REQUIRE(wait_for([&] { return ended > 0; }));
  CHECK(ended == 1);
  CHECK(exit_code == 3);
  CHECK(run.game().isEmpty());
  CHECK(heard.lines == QStringList{"running", "game GGPE02", "launched", "stopped", "no game"});
  CHECK(fs::exists(dir.home.user_dir / "logs" / "GGPE02.log"));
}

TEST_CASE("a program that is not a game has the controllers only, and may skip the on-launch step") {
  TestHome dir("opengp_launcher_run_other");
  GameRun run(dir.home);
  Heard heard(run);
  QObject context;
  QString error;
  bool ended = false;
  GameRun::Program program = fake_game(0);
  program.id = QStringLiteral("arcade-gdx");
  program.name = QStringLiteral("Arcade GDX");
  program.game = false;
  program.on_launch = false;
  REQUIRE_MESSAGE(run.start(program, &context, [&](const GameProcess::Result&) { ended = true; }, &error),
                  error.toStdString());
  CHECK(run.running());
  CHECK(run.game().isEmpty());
  CHECK(run.started_here(QStringLiteral("arcade-gdx")));
  CHECK(heard.lines == QStringList{"running"});

  // A game can't be started while it runs, and the player is told what to close.
  CHECK_FALSE(run.start(fake_game(0), &context, [](const GameProcess::Result&) {}, &error));
  CHECK(error == QStringLiteral("Close Arcade GDX first."));

  REQUIRE(wait_for([&] { return ended; }));
  CHECK(heard.lines == QStringList{"running", "stopped"});
  CHECK(fs::exists(dir.home.user_dir / "logs" / "arcade-gdx.log"));
}

TEST_CASE("a program that can't be started is over at once, and an end is not reported to an object that has gone") {
  TestHome dir("opengp_launcher_run_missing");
  GameRun run(dir.home);
  Heard heard(run);
  QString error;
  GameRun::Program missing = fake_game(0);
  missing.exe = utf8(dir.home.dir / "no-such-game");
  bool told = false;
  {
    QObject context;
    CHECK_FALSE(run.start(missing, &context, [&](const GameProcess::Result&) { told = true; }, &error));
    CHECK_FALSE(error.isEmpty());
    CHECK_FALSE(run.running());
    // Let go of the controllers, then took them back.
    CHECK(heard.lines == QStringList{"running", "game GGPE02", "stopped", "no game"});

    REQUIRE(run.start(fake_game(0), &context, [&](const GameProcess::Result&) { told = true; }, &error));
  }
  REQUIRE(wait_for([&] { return !run.running(); }));
  CHECK_FALSE(told);
}

// Last: the lock is held until the tests end.
TEST_CASE("a game something else started is running too, and nothing is started beside it") {
  TestHome dir("opengp_launcher_run_elsewhere");
  GameRun run(dir.home);
  Heard heard(run);
  QCoreApplication::processEvents();  // the first look: nothing
  CHECK_FALSE(run.running());

  REQUIRE(app::lock_user_dir(dir.home.user_dir, "GGPE02"));
  REQUIRE(wait_for([&] { return run.running(); }));  // at the next look
  CHECK(run.game() == QStringLiteral("GGPE02"));
  CHECK_FALSE(run.started_here(QStringLiteral("GGPE02")));
  CHECK(heard.lines == QStringList{"running", "game GGPE02"});

  QObject context;
  QString error;
  CHECK_FALSE(run.start(fake_game(0), &context, [](const GameProcess::Result&) {}, &error));
  CHECK(error == QStringLiteral("Close the game that's running first."));
}

int main(int argc, char** argv) {
  QCoreApplication app(argc, argv);
  return doctest::Context(argc, argv).run();
}

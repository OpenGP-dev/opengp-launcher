// SPDX-License-Identifier: GPL-3.0-or-later
//
// Signing in to the Internet Ranking with Discord, as the games' menu does,
// with OpenGP's own code (online::Client). The session goes in
// user/online.toml, which the games read when they start. The launcher sends
// no times itself, and leaves the games' unsent ones in the file as they are.
// A running game has the file, so the launcher lets go of it until the game
// ends.
#pragma once

#include <QObject>
#include <QTimer>
#include <QtQmlIntegration>
#include <memory>

namespace online {
class Client;
}

class QQmlEngine;
class QJSEngine;

namespace launcher {

class Online : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  Q_PROPERTY(bool available READ available NOTIFY changed)  // a server is set (settings.toml)
  Q_PROPERTY(int state READ state NOTIFY changed)           // 0 signed out, 1 signing in, 2 signed in
  Q_PROPERTY(QString name READ name NOTIFY changed)         // the player's, when signed in

 public:
  // `state_path` is user/online.toml ("" without an OpenGP folder: never available).
  explicit Online(QString state_path, QObject* parent = nullptr);
  ~Online() override;
  static Online* create(QQmlEngine*, QJSEngine*);

  bool available() const { return available_; }
  int state() const { return state_; }
  QString name() const { return name_; }

  Q_INVOKABLE void signIn();
  Q_INVOKABLE void cancelSignIn();
  Q_INVOKABLE void signOut();

  // While a game runs it has online.toml: let go of it, and read it again
  // afterwards (after the settings, for the server's address).
  void suspend();
  void resume();

 signals:
  void changed();
  void message(const QString& text, bool problem);

 private:
  // Picks up the client's state, and opens the sign-in page it asks for.
  void poll();

  static inline Online* instance_ = nullptr;
  QString state_path_;
  std::unique_ptr<online::Client> client_;
  QTimer timer_;
  bool available_ = false;
  int state_ = 0;
  QString name_;
};

}  // namespace launcher

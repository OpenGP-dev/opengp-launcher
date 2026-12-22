// SPDX-License-Identifier: GPL-3.0-or-later
//
// Updates for an installed package, for QML. With the news (qt/news.h), the
// launcher looks at the latest release (LAUNCHER_RELEASES_URL: the
// launcher's, whose tag is the launcher's version and whose files are
// OpenGP's packages; see core/update.h). When its launcher or its OpenGP is
// newer, Home offers it. Installing it downloads this computer's package,
// checks it against the SHA-256 GitHub gives for it, unpacks it into
// <package>/update/ with the system's tar, makes sure its launcher runs, puts
// its files in place of the old ones and opens the new launcher. Without a
// package for this computer, or outside an installed package, Home offers
// only the release's page. With beta builds on, it looks at OpenGP's own
// pre-releases too (LAUNCHER_BETAS_URL); core/update.h's choose_update says
// which one is offered.
#pragma once

#include <QCryptographicHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QtQmlIntegration>

#include "core/update.h"

class QFile;
class QJsonDocument;
class QJsonObject;
class QJSEngine;
class QNetworkReply;
class QProcess;
class QQmlEngine;

namespace launcher {

class Updater : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  // The update: "OpenGP 1.0.2", "OpenGP 1.0.2.1 beta", "OpenGP Launcher 1.0.2", or "" for none.
  Q_PROPERTY(QString name READ name NOTIFY changed)
  Q_PROPERTY(QString page READ page NOTIFY changed)  // its release page
  Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)  // else Home offers only its page
  Q_PROPERTY(bool rebuilds READ rebuilds NOTIFY changed)      // another OpenGP: the games are built again afterwards
  Q_PROPERTY(bool beta READ beta NOTIFY changed)              // the update is a beta build
  Q_PROPERTY(bool goingBack READ goingBack NOTIFY changed)    // the update is a beta's way back to the latest release
  Q_PROPERTY(bool betas READ betas WRITE setBetas NOTIFY betasChanged)  // offer beta builds
  Q_PROPERTY(int sizeMB READ sizeMB NOTIFY changed)           // the download
  Q_PROPERTY(int state READ state NOTIFY changed)
  Q_PROPERTY(double progress READ progress NOTIFY changed)    // of the download, 0 to 1

 public:
  // Waiting: unpacked and checked, until the build or the game ends.
  enum State { Idle, Downloading, Unpacking, Waiting, Installing };
  Q_ENUM(State)

  // No default parent, as News (QML would make a second Updater).
  explicit Updater(QObject* parent);
  ~Updater() override;
  static Updater* create(QQmlEngine*, QJSEngine*);
  static Updater* instance() { return instance_; }

  QString name() const;
  QString page() const { return name().isEmpty() ? QString() : offered_.page; }
  bool canInstall() const;
  bool rebuilds() const;
  bool beta() const { return offer_ == Offer::Beta; }
  bool goingBack() const { return offer_ == Offer::GoBack; }
  bool betas() const;
  void setBetas(bool betas);
  int sizeMB() const { return static_cast<int>((offered_.size + 999999) / 1000000); }
  int state() const { return state_; }
  double progress() const { return progress_; }

  // Looks at the releases again (News does, with the news).
  void check();
  Q_INVOKABLE void install();
  Q_INVOKABLE void cancel();

  // Once the window has closed after an update: opens the new launcher.
  void restart_if_updated();

 signals:
  void changed();
  void betasChanged();

 private:
  // A release on GitHub: its versions, page and package for this computer.
  struct Release {
    QString launcher, opengp;  // a beta's release doesn't say its launcher's
    QString page, asset_name, asset_url, sha256;
    qint64 size = 0;
  };

  void fetch(const QUrl& url, void (Updater::*read)(const QJsonDocument& answer, bool local));
  void read_latest(const QJsonDocument& answer, bool local);
  void read_betas(const QJsonDocument& answer, bool local);
  static bool read_release(const QJsonObject& json, bool beta, bool local, Release* release);
  void choose();
  void idle();
  void finish_download();
  bool take(const QByteArray& data);  // a part of the download: false if it can't be
  void unpack();
  void check_unpacked();
  void apply();
  void fail(const QString& why);
  void stop();
  void clean_up();

  static inline Updater* instance_ = nullptr;
  QNetworkAccessManager network_;
  QString program_;            // the launcher's, as it was when it started
  bool self_in_home_ = false;  // the launcher is the package's own (not --home elsewhere)
  // The latest release and the newest beta, as GitHub last had them, and the
  // one offered, which stays while it is downloaded and installed.
  Release latest_, newest_beta_, offered_;
  Offer offer_ = Offer::None;
  State state_ = Idle;
  double progress_ = 0;
  QNetworkReply* reply_ = nullptr;
  QFile* archive_ = nullptr;
  QCryptographicHash hash_{QCryptographicHash::Sha256};
  qint64 received_ = 0;
  QProcess* process_ = nullptr;  // tar, then the new launcher's --version
  bool stopping_ = false;
  bool restart_ = false;
};

}  // namespace launcher

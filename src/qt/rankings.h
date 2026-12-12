// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Internet Ranking for QML (each game's Rankings tab): the game's records
// for each course by class and direction, and one course's board, read from
// OpenGP's services (LAUNCHER_ONLINE_URL, OpenGP-dev/opengp-services) when the
// tab is shown. Nothing is sent but the requests; nothing is kept between runs.
#pragma once

#include <QDateTime>
#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QVariantList>
#include <QtQmlIntegration>

#include "core/rankings.h"

class QNetworkReply;
class QQmlEngine;
class QJSEngine;

namespace launcher {

class Rankings : public QObject {
  Q_OBJECT
  QML_ELEMENT
  QML_SINGLETON
  // GGPE02 or GGPE01 (or the services' gp2, gp1). Another game's choices start over.
  Q_PROPERTY(QString game READ game WRITE setGame NOTIFY changed)
  // The game's classes, slower first: [{label: "100cc", value: 1}] (GP 2 1 and 2, GP 1 0 and 1).
  Q_PROPERTY(QVariantList engines READ engines NOTIFY changed)
  Q_PROPERTY(bool karts READ karts NOTIFY changed)  // its times say which kart (GP 1's don't)
  Q_PROPERTY(int engine READ engine WRITE setEngine NOTIFY changed)               // one of engines' values
  Q_PROPERTY(QString direction READ direction WRITE setDirection NOTIFY changed)  // "normal" or "reverse"
  Q_PROPERTY(int course READ course WRITE setCourse NOTIFY changed)               // 0-15 (GP 1 0-11), -1 none yet
  // [{course, cup, name, record, players, firstOfCup}] for this class and direction.
  Q_PROPERTY(QVariantList courses READ courses NOTIFY changed)
  Q_PROPERTY(QString courseName READ courseName NOTIFY changed)
  Q_PROPERTY(QString chartLabel READ chartLabel NOTIFY changed)  // "Yoshi Cup · 100cc · Normal"
  Q_PROPERTY(State coursesState READ coursesState NOTIFY changed)
  // [{rank, player, character, kart, time, date, card}], fastest first.
  Q_PROPERTY(QVariantList entries READ entries NOTIFY boardChanged)
  Q_PROPERTY(State boardState READ boardState NOTIFY boardChanged)

 public:
  enum State { Idle, Loading, Ready, Failed };
  Q_ENUM(State)

  // No default parent: with a default constructor QML would make a second
  // Rankings of its own instead of calling create().
  explicit Rankings(QObject* parent);
  static Rankings* create(QQmlEngine*, QJSEngine*);

  QString game() const { return QString::fromUtf8(board_->game_id); }
  void setGame(const QString& game);
  QVariantList engines() const;
  bool karts() const { return board_->karts; }
  int engine() const { return engine_; }
  void setEngine(int engine);
  QString direction() const { return direction_; }
  void setDirection(const QString& direction);
  int course() const { return course_; }
  void setCourse(int course);
  QVariantList courses() const;
  QString courseName() const;
  QString chartLabel() const;
  State coursesState() const { return courses_state_; }
  QVariantList entries() const { return entries_; }
  State boardState() const { return board_state_; }

  // The tab is shown: the courses (unless read in the last minute) and the board.
  Q_INVOKABLE void open();
  // After a failure, or to see newer times.
  Q_INVOKABLE void refresh();
  // This board on OpenGP's website.
  Q_INVOKABLE QString webPage() const;

 signals:
  void changed();
  void boardChanged();

 private:
  struct Chart {
    qint64 record_ms = 0;
    int players = 0;
  };

  QNetworkReply* get(const QString& path);  // under /v1/rankings/<game>
  void load_courses();
  void load_board();
  static QString key(int course, const QString& direction, int engine);

  static inline Rankings* instance_ = nullptr;
  QNetworkAccessManager network_;
  const rankings::Board* board_ = &rankings::kGp2;
  int engine_ = rankings::kGp2.engines[0];
  QString direction_ = QStringLiteral("normal");
  int course_ = -1;
  QHash<QString, Chart> charts_;
  QDateTime courses_read_;
  State courses_state_ = Idle;
  QVariantList entries_;
  State board_state_ = Idle;
  QPointer<QNetworkReply> courses_reply_, board_reply_;
};

}  // namespace launcher

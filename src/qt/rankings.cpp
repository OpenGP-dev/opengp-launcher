// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/rankings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkReply>
#include <QQmlEngine>
#include <optional>


namespace launcher {

namespace {

constexpr qint64 kMaxAnswer = 1024 * 1024;
constexpr qint64 kCoursesFreshSecs = 60;

// The whole answer, or nothing for a failure (or one too large to be the server's).
std::optional<QJsonObject> answer(QNetworkReply* reply) {
  const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  if (reply->error() != QNetworkReply::NoError || status != 200) {
    qWarning("rankings: %s (HTTP %d)", qPrintable(reply->errorString()), status);
    return std::nullopt;
  }
  const QByteArray body = reply->read(kMaxAnswer + 1);
  if (body.size() > kMaxAnswer) return std::nullopt;
  const QJsonDocument doc = QJsonDocument::fromJson(body);
  if (!doc.isObject()) return std::nullopt;
  return doc.object();
}

}  // namespace

Rankings::Rankings(QObject* parent) : QObject(parent) {
  instance_ = this;
  network_.setTransferTimeout(15000);
}

Rankings* Rankings::create(QQmlEngine*, QJSEngine*) {
  QJSEngine::setObjectOwnership(instance_, QJSEngine::CppOwnership);
  return instance_;
}

QString Rankings::key(int course, const QString& direction, int engine) {
  return QStringLiteral("%1|%2|%3").arg(course).arg(direction).arg(engine);
}

void Rankings::setGame(const QString& game) {
  const rankings::Board* board = rankings::board(game.toStdString());
  if (!board || board == board_) return;
  // Start over: the other game's answers, if any come, are not this one's.
  for (QPointer<QNetworkReply>* r : {&courses_reply_, &board_reply_})
    if (QNetworkReply* old = *r) {
      *r = nullptr;
      old->abort();
    }
  board_ = board;
  engine_ = board->engines[0];
  direction_ = QStringLiteral("normal");
  course_ = -1;
  charts_.clear();
  courses_state_ = Idle;
  entries_.clear();
  board_state_ = Idle;
  emit changed();
  emit boardChanged();
}

QVariantList Rankings::engines() const {
  QVariantList list;
  for (std::size_t i = 0; i < board_->engines.size(); ++i)
    list.append(QVariantMap{{QStringLiteral("label"), QString::fromUtf8(board_->engine_names[i])},
                            {QStringLiteral("value"), board_->engines[i]}});
  return list;
}

void Rankings::setEngine(int engine) {
  if (*rankings::engine(*board_, engine) == '\0') return;
  if (engine == engine_) return;
  engine_ = engine;
  emit changed();
  load_board();
}

void Rankings::setDirection(const QString& direction) {
  if (direction != QLatin1String("normal") && direction != QLatin1String("reverse")) return;
  if (direction == direction_) return;
  direction_ = direction;
  emit changed();
  load_board();
}

void Rankings::setCourse(int course) {
  if (course < 0 || course >= board_->courses || course == course_) return;
  course_ = course;
  emit changed();
  load_board();
}

QVariantList Rankings::courses() const {
  QVariantList list;
  for (int course = 0; course < board_->courses; ++course) {
    const auto it = charts_.constFind(key(course, direction_, engine_));
    QVariantMap c;
    c[QStringLiteral("course")] = course;
    c[QStringLiteral("cup")] = QString::fromUtf8(rankings::cup(*board_, course));
    c[QStringLiteral("name")] = QString::fromUtf8(rankings::course(*board_, course));
    c[QStringLiteral("firstOfCup")] = course % 2 == 0;
    c[QStringLiteral("record")] =
        it == charts_.cend() ? QString() : QString::fromStdString(rankings::format_time(it->record_ms));
    c[QStringLiteral("players")] = it == charts_.cend() ? 0 : it->players;
    list.append(c);
  }
  return list;
}

QString Rankings::courseName() const { return QString::fromUtf8(rankings::course(*board_, course_)); }

QString Rankings::chartLabel() const {
  if (course_ < 0) return {};
  return QStringLiteral("%1 · %2 · %3")
      .arg(QString::fromUtf8(rankings::cup(*board_, course_)), QString::fromUtf8(rankings::engine(*board_, engine_)),
           direction_ == QLatin1String("reverse") ? QStringLiteral("Reverse") : QStringLiteral("Normal"));
}

QString Rankings::webPage() const {
  // #game=gp1&course=3&cc=50&dir=reverse
  QString page = QStringLiteral("https://opengp.officiallysp.net/rankings.html#game=") + QString::fromUtf8(board_->game);
  if (course_ >= 0) {
    QString cc = QString::fromUtf8(rankings::engine(*board_, engine_));
    cc.chop(2);  // "cc"
    page += QStringLiteral("&course=%1&cc=%2&dir=%3").arg(course_).arg(cc, direction_);
  }
  return page;
}

void Rankings::open() {
  if (courses_state_ == Loading) return;
  if (courses_state_ == Ready && courses_read_.secsTo(QDateTime::currentDateTimeUtc()) < kCoursesFreshSecs) return;
  load_courses();
}

void Rankings::refresh() { load_courses(); }

QNetworkReply* Rankings::get(const QString& path) {
  QNetworkRequest request(QUrl(QStringLiteral(LAUNCHER_ONLINE_URL "/v1/rankings/") + QString::fromUtf8(board_->game) + path));
  request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("OpenGP-Launcher/" LAUNCHER_VERSION));
  request.setRawHeader("Accept", "application/json");
  return network_.get(request);
}

void Rankings::load_courses() {
  // The one before is dropped first, so its answer (cancelled) is not taken for this one's.
  if (QNetworkReply* old = courses_reply_) {
    courses_reply_ = nullptr;
    old->abort();
  }
  courses_state_ = Loading;
  emit changed();
  QNetworkReply* reply = get(QStringLiteral("/charts"));
  courses_reply_ = reply;
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    reply->deleteLater();
    if (reply != courses_reply_) return;  // a newer request took its place
    const std::optional<QJsonObject> data = answer(reply);
    if (!data) {
      courses_state_ = Failed;
      emit changed();
      return;
    }
    charts_.clear();
    QJsonObject busiest;
    for (const QJsonValue v : (*data)[QStringLiteral("charts")].toArray()) {
      const QJsonObject c = v.toObject();
      const int course = c[QStringLiteral("course")].toInt(-1);
      const int engine = c[QStringLiteral("engine_class")].toInt();
      const QString direction = c[QStringLiteral("direction")].toString();
      if (course < 0 || course >= board_->courses || *rankings::engine(*board_, engine) == '\0') continue;
      Chart chart;
      chart.record_ms = c[QStringLiteral("record_ms")].toInteger();
      chart.players = c[QStringLiteral("players")].toInt();
      charts_.insert(key(course, direction, engine), chart);
      if (chart.players > busiest[QStringLiteral("players")].toInt()) busiest = c;
    }
    courses_read_ = QDateTime::currentDateTimeUtc();
    courses_state_ = Ready;
    // Nothing chosen yet: the busiest course, in its class and direction.
    if (course_ < 0 && !busiest.isEmpty()) {
      course_ = busiest[QStringLiteral("course")].toInt();
      engine_ = busiest[QStringLiteral("engine_class")].toInt();  // one of the game's (as above)
      direction_ = busiest[QStringLiteral("direction")].toString() == QLatin1String("reverse")
                       ? QStringLiteral("reverse")
                       : QStringLiteral("normal");
    } else if (course_ < 0) {
      course_ = 0;
    }
    emit changed();
    load_board();
  });
}

void Rankings::load_board() {
  if (QNetworkReply* old = board_reply_) {
    board_reply_ = nullptr;
    old->abort();
  }
  if (course_ < 0) return;
  board_state_ = Loading;
  emit boardChanged();
  QNetworkReply* reply =
      get(QStringLiteral("/boards/%1/%2/%3?limit=100").arg(course_).arg(direction_).arg(engine_));
  board_reply_ = reply;
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    reply->deleteLater();
    if (reply != board_reply_) return;
    const std::optional<QJsonObject> data = answer(reply);
    if (!data) {
      board_state_ = Failed;
      entries_.clear();
      emit boardChanged();
      return;
    }
    entries_.clear();
    const QLocale locale = QLocale::system();
    for (const QJsonValue v : (*data)[QStringLiteral("entries")].toArray()) {
      const QJsonObject e = v.toObject();
      QVariantMap row;
      row[QStringLiteral("rank")] = e[QStringLiteral("rank")].toInt();
      row[QStringLiteral("player")] = e[QStringLiteral("player")].toObject()[QStringLiteral("display_name")].toString();
      row[QStringLiteral("character")] =
          QString::fromUtf8(rankings::character(*board_, e[QStringLiteral("character")].toInt(-1)));
      row[QStringLiteral("kart")] = QString::fromUtf8(rankings::kart(*board_, e[QStringLiteral("kart")].toInt(-1)));
      row[QStringLiteral("time")] =
          QString::fromStdString(rankings::format_time(e[QStringLiteral("time_ms")].toInteger()));
      const qint64 created = e[QStringLiteral("created_at")].toInteger();
      row[QStringLiteral("date")] =
          created > 0 ? locale.toString(QDateTime::fromMSecsSinceEpoch(created).date(), QStringLiteral("d MMM yyyy"))
                      : QString();
      row[QStringLiteral("card")] = e[QStringLiteral("card_name")].toString();
      entries_.append(row);
    }
    board_state_ = Ready;
    emit boardChanged();
  });
}

}  // namespace launcher

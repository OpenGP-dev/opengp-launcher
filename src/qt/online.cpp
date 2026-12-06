// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/online.h"

#include <QDesktopServices>
#include <QQmlEngine>
#include <QUrl>
#include <string>

#include "online/client.h"
#include "qt/game_settings.h"

namespace launcher {

namespace {

// This build's system and processor, for the OpenGP-Client header
// ("windows-x64"), as the games give it.
std::string platform_name() {
#if defined(_WIN32)
  std::string name = "windows";
#elif defined(__APPLE__)
  std::string name = "macos";
#else
  std::string name = "linux";
#endif
#if defined(__aarch64__) || defined(_M_ARM64)
  return name + "-arm64";
#elif defined(__x86_64__) || defined(_M_X64)
  return name + "-x64";
#else
  return name + "-other";
#endif
}

}  // namespace

Online::Online(QString state_path, QObject* parent) : QObject(parent), state_path_(std::move(state_path)) {
  instance_ = this;
  // Signing in finishes (or the server ends the session) on the client's thread.
  timer_.setInterval(250);
  connect(&timer_, &QTimer::timeout, this, &Online::poll);
  resume();
}

Online::~Online() {
  client_.reset();  // before the messages it sends here
  instance_ = nullptr;
}

Online* Online::create(QQmlEngine*, QJSEngine*) {
  QJSEngine::setObjectOwnership(instance_, QJSEngine::CppOwnership);
  return instance_;
}

void Online::signIn() {
  if (client_) client_->sign_in();
  poll();
}

void Online::cancelSignIn() {
  if (client_) client_->cancel_sign_in();
  poll();
}

void Online::signOut() {
  if (client_) client_->sign_out();
  poll();
}

void Online::suspend() {
  timer_.stop();
  client_.reset();
  poll();
}

void Online::resume() {
  const GameSettings* settings = GameSettings::instance();
  available_ = !state_path_.isEmpty() && settings && !settings->onlineServer().empty();
  if (available_ && !client_) {
    online::Config config;
    config.server = settings->onlineServer();
    config.state_path = state_path_.toStdString();
    config.client = std::string("OpenGP/") + OPENGP_VERSION + " (" + platform_name() + "; launcher)";
    // From the client's thread; dropped if this is gone by then.
    config.notify = [this](const std::string& text, bool problem) {
      QMetaObject::invokeMethod(
          this, [this, t = QString::fromStdString(text), problem] { emit message(t, problem); }, Qt::QueuedConnection);
    };
    client_ = std::make_unique<online::Client>(std::move(config));
    timer_.start();
  }
  poll();
  emit changed();
}

void Online::poll() {
  int state = 0;
  QString name;
  if (client_) {
    const online::Client::View v = client_->view();
    state = static_cast<int>(v.state);
    name = QString::fromStdString(v.name);
    if (const std::string url = client_->take_browser_url(); !url.empty())
      if (!QDesktopServices::openUrl(QUrl(QString::fromStdString(url))))
        emit message(QStringLiteral("The browser can't be opened."), true);
  }
  if (state == state_ && name == name_) return;
  state_ = state;
  name_ = name;
  emit changed();
}

}  // namespace launcher

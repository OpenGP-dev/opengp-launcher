// SPDX-License-Identifier: GPL-3.0-or-later
//
// Reading a disc image in the background, to compare it with the known good
// dumps (core/dump_check.h). One image at a time.
#pragma once

#include <QObject>
#include <QString>
#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

#include "core/dump_check.h"

namespace launcher {

class ImageVerifier : public QObject {
  Q_OBJECT

 public:
  struct Outcome {
    QString id;         // the game
    std::string image;  // and the image that was read
    bool ok = false;    // it could be read: `check` says what it is
    DumpCheck check;
    std::string error;
    // The image's size and time before it was read: a change while it is
    // read makes the check stale.
    std::int64_t size = 0, modified = 0;
  };

  using QObject::QObject;
  ~ImageVerifier() override;

  const QString& id() const { return id_; }      // the game whose image is being read, or ""
  double progress() const { return progress_; }  // 0 to 1

  // Reads `image`, the disc image of game `id`. Not while another is read.
  void start(const QString& id, const std::string& image);

 signals:
  void changed();  // id() or progress()
  void finished(const launcher::ImageVerifier::Outcome& outcome);  // after changed()

 private:
  QString id_;
  double progress_ = 0;
  std::thread thread_;
  std::atomic<bool> stop_{false};  // the launcher is closing
};

}  // namespace launcher

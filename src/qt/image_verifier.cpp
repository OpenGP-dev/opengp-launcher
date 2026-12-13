// SPDX-License-Identifier: GPL-3.0-or-later

#include "qt/image_verifier.h"

namespace launcher {

ImageVerifier::~ImageVerifier() {
  stop_ = true;
  if (thread_.joinable()) thread_.join();
}

void ImageVerifier::start(const QString& id, const std::string& image) {
  if (!id_.isEmpty()) return;
  if (thread_.joinable()) thread_.join();
  id_ = id;
  progress_ = 0;
  emit changed();
  thread_ = std::thread([this, id, image] {
    Outcome outcome;
    outcome.id = id;
    outcome.image = image;
    image_stamp(image, &outcome.size, &outcome.modified);
    int shown = 0;
    outcome.ok = check_dump(image, id.toStdString(), [this, &shown](double fraction) {
      const int percent = static_cast<int>(fraction * 100);
      if (percent == shown) return;
      shown = percent;
      QMetaObject::invokeMethod(this, [this, fraction] {
        progress_ = fraction;
        emit changed();
      }, Qt::QueuedConnection);
    }, &stop_, &outcome.check, &outcome.error);
    QMetaObject::invokeMethod(this, [this, outcome] {
      id_.clear();
      emit changed();
      emit finished(outcome);
    }, Qt::QueuedConnection);
  });
}

}  // namespace launcher

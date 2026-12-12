// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/arcade_gdx.h"

#include <cctype>
#include <sstream>

namespace launcher {

std::vector<std::string> arcade_gdx_args(ArcadeGdxAction action) {
  switch (action) {
    case ArcadeGdxAction::Version: return {"--version"};
    case ArcadeGdxAction::Play: return {"--play"};
    case ArcadeGdxAction::Config: return {"--config"};
  }
  return {};
}

std::string arcade_gdx_version(const std::string& output) {
  static const std::string kPrefix = "Arcade GDX ";
  std::istringstream lines(output);
  std::string line;
  while (std::getline(lines, line)) {
    while (!line.empty() && std::isspace(static_cast<unsigned char>(line.back()))) line.pop_back();
    if (line.rfind(kPrefix, 0) != 0) continue;
    const std::string version = line.substr(kPrefix.size());
    // x.y.z, perhaps with a suffix (1.1.0-beta): starts with a digit, no spaces.
    if (version.empty() || !std::isdigit(static_cast<unsigned char>(version[0])) ||
        version.find_first_of(" \t") != std::string::npos)
      continue;
    return version;
  }
  return {};
}

const std::vector<std::string>& arcade_gdx_unset_env() {
  static const std::vector<std::string> kVars = {
      "LD_LIBRARY_PATH", "OPENGP_LAUNCHER",           "QT_PLUGIN_PATH",
      "QML2_IMPORT_PATH", "QML_IMPORT_PATH",          "QT_QPA_PLATFORM_PLUGIN_PATH",
  };
  return kVars;
}

}  // namespace launcher

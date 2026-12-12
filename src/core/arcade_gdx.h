// SPDX-License-Identifier: GPL-3.0-or-later
//
// Arcade GDX, MrPinguimBr's loader for Mario Kart Arcade GP DX
// (https://github.com/MrPinguimBr/Arcade-GDX): the GP DX page starts a copy
// the player has installed. Only through its command line: the launcher never
// reads or writes its files (cards, mkdxhook.ini), and never downloads or
// updates it.
//
//   ArcadeGDX --version   prints "Arcade GDX x.y.z"
//   ArcadeGDX --play      plays (with nothing built yet, opens its window,
//                         which builds the game from the player's copy)
//   ArcadeGDX --config    controls, Banapass cards and options
//
// It is never given --data, so it keeps everything in its own recompdata
// folder however it's started.
#pragma once

#include <string>
#include <vector>

namespace launcher {

enum class ArcadeGdxAction { Version, Play, Config };

std::vector<std::string> arcade_gdx_args(ArcadeGdxAction action);

// The version in its --version output ("Arcade GDX 1.0.17" -> "1.0.17"), or
// "" if the output isn't Arcade GDX's.
std::string arcade_gdx_version(const std::string& output);

// What the launcher takes out of the environment it gets: the library path
// (Arcade GDX would hand it to Wine, gamescope and winetricks: its issue #5),
// the variable that tells OpenGP's games the launcher started them, and Qt's
// search paths, which would point Arcade GDX's own Qt at the launcher's.
const std::vector<std::string>& arcade_gdx_unset_env();

}  // namespace launcher

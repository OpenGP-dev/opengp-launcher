# Changelog

## Unreleased

- On a beta build of OpenGP, the launcher says so: a **BETA** badge on every page, a line on Home, and
  the version in the window's title.
- The side bar's Settings button no longer runs off the bottom of the smallest window.

## 1.1.3 (2026-12-22)

With OpenGP 1.1.3: a welcome page for new players, and beta builds of OpenGP for those who turn
them on.

- **Welcome**: a new install opens with a welcome page: add each game's disc image (and see what
  the check of it found), choose the video settings (Full screen, Resolution, Aspect ratio, and
  Graphics API on Windows), and sign in to the Internet Ranking with Discord. **Get started** goes
  to Home; **Settings > Launcher > Welcome page** opens it again. Players updating from an earlier
  launcher don't see it by itself.
- **Settings > Launcher > Beta builds** offers test builds of OpenGP as updates too, with fixes that
  haven't been checked on every computer yet. It's off unless you turn it on, and turning it off
  offers the way back to the normal release.
- **Updates**: the prompt says in a paragraph of its own that each game needs **Update** pressed
  after OpenGP restarts, as that part was easy to miss.
- OpenGP (the `external/OpenGP` submodule) is updated to 1.1.3.

## 1.1.2 (2026-12-13)

With OpenGP 1.1.2: signing in comes back to the launcher itself, and games started from Steam on
Linux no longer build again each time.

- **Settings > Game**: signing in to the Internet Ranking comes back to the launcher. Once you
  approve in Discord, the browser shows a page that says you can close the tab. A sign-in link
  someone else started can't sign them in as you any more
  ([OpenGP#67](https://github.com/OpenGP-dev/OpenGP/pull/67)).
- Started from Steam on Linux, the launcher no longer says the games were built by another version
  of OpenGP, which made building one start over each time it finished
  ([OpenGP#60](https://github.com/OpenGP-dev/OpenGP/issues/60)).
- OpenGP (the `external/OpenGP` submodule) is updated to 1.1.2.

## 1.1.1 (2026-12-12)

With OpenGP 1.1.1: GP 1 is on the Internet Ranking, wheels have a steering range, and CHD disc
images work.

- **Rankings** (GP 1): GP 1 now has a Rankings tab with its Time Attack times at 50cc and 150cc.
  **Website** opens the board on OpenGP's site.
- **Settings > Controls**: wheels and other controllers get **Wheel rotation** and **Steering
  range**, as in the game's menu.
- **Disc images**: CHD images can now be added and are checked against the known good dumps.
- **Disc images**: an image of another release of a game now says which release it is.
- **Settings > Game**: **Ghost** says the staff ghost races at 150cc in GP 2 and 50cc in GP 1.
- OpenGP (the `external/OpenGP` submodule) is updated to 1.1.1.

## 1.1.0 (2026-12-06)

With OpenGP 1.1.0: a **Rankings** tab for GP 2's Internet Ranking, and Settings that match the game's menu.

- **Rankings** (GP 2): a new tab with the Internet Ranking's Time Attack times. Pick a class,
  direction and course to see its board. **Website** opens the same board on OpenGP's site.
- **Settings > Video**: on Windows, **Graphics API** chooses the one the game tries first: Auto,
  Vulkan or Direct3D 12 (for a PC whose Vulkan driver is installed but draws wrongly or crashes).
  If the one chosen can't be used, the game uses the other.
- **Settings** match the game's menu: the same pages in the same order (Game, Video, Sound,
  Controls, Camera, Linked cabinets, then Launcher), the same headings and the same wording.
- **Settings > Game**: **Ghost** (Time Attack), **Brake goes back**, and **Internet Ranking**:
  sign in with Discord and choose whether to send your Time Attack times.
- **Settings > Controls**: **Restore defaults** asks first; **Controls file** opens its folder;
  OpenGP's own controls (the performance overlay) are under their own heading.
- **Settings > Camera**: **Current camera device** says which camera the game will use.
- OpenGP (the `external/OpenGP` submodule) is updated to 1.1.0.

## 1.0.1 (2026-11-02)

With OpenGP 1.0.1, the launcher can update OpenGP, itself included. Launcher 1.0.0 can't: from it,
download 1.0.1 by hand once.

- **Updates**: when a new release is out, a notice at the top of every page offers it ("OpenGP
  1.0.2 is out.", or "OpenGP Launcher 1.0.2 is out." for a new launcher alone). **Update**
  downloads the package for your computer, checks it against the SHA-256 GitHub gives for it, makes
  sure its launcher starts, puts it in place of this version and opens the new launcher. Your
  saves, settings, disc images, the compiler and the games you built stay; after a new OpenGP, each
  game shows **Update** to build it for that version. If anything goes wrong, nothing changes and
  the launcher says why. While a game runs or is being built, the update waits for it to end.
  **Stop** stops a download. Without a package for your computer, **Download** opens the release
  page instead.
- The launcher looks for new releases among its own (OpenGP-dev/opengp-launcher), which carry
  OpenGP's packages, instead of OpenGP's, so it sees a new launcher as well as a new OpenGP.
- **Home**: the news, or what's new in this version, down the left and taller; the games down the
  right.

## 1.0.0 (2026-11-02)

The first release of the OpenGP Launcher, with OpenGP 1.0.1, OpenGP's first public release. The
launcher is one window to play Mario Kart Arcade GP 2 and GP 1, set them up and look after them. It
comes in OpenGP 1.0.1's installer packages as `OpenGP` (`OpenGP.exe`, `OpenGP.app`), the program
players run, with the Qt it needs. It builds OpenGP 1.0.1's own libraries from the `external/OpenGP`
submodule, so it reads and writes the games' files exactly as the games do. It also opens an
OpenGP 1.0.0 package folder.

### The launcher

- **Home**: each game with the next thing to do (add its disc image, install or build it, update
  it, play it), and news from the OpenGP team, kept for when you are offline.
- **Update notices**: in an installed package, Home says when a newer OpenGP is out ("OpenGP 1.0.2
  is out."), with a **Download** button that opens its release page on GitHub. The launcher looks
  at OpenGP's latest release when it starts and every half hour, and not at all with the news
  turned off (Settings, Launcher). It downloads nothing else and changes nothing.
- **Play** either game (GP 2 first; GP 1 when you have it), with one-off options: start in the test
  menu, or log the game's own messages. A game runs without a console window, with its output in
  `user/logs/`. `--play` starts the game at once, for shortcuts. The launcher follows a game that
  restarts itself for its test menu until it really ends.
- When a game ends, the launcher says why it could not run, that it crashed (naming
  `user/crash-report.txt`) or that it stopped responding (naming `user/hang-report.txt`), and shows
  the save failures the game could not show.
- **Disc images**: add one with **Add disc image**, by dropping an `.iso` or `.gcm` on the window,
  or by dropping it on the launcher itself. Each image is checked in the background against the
  known good dump of its game, and the Play tab shows the result. When a file can't be used, the
  launcher says why: a compressed image (and how to convert it), not a disc, or another game or
  region.
- **Building the games**: in an installed package, install them with OpenGP's installer, update
  them after a new OpenGP, or uninstall them; in a source tree, build them with CMake. Both show
  their progress and can be stopped: **Stop** says the install is stopping, and a compiler download
  or a compile that has already started finishes first. Closing the window during an install or a
  build stops it first, with the window still up. A failed install keeps its output in
  `user/logs/`; a source build's output is in `build/<preset>/launcher-build.log`.
- **Settings**: video, sound, game, camera, linked cabinets and controls (keyboard, gamepads,
  wheels), written to the same `user/settings.toml` and `user/controls.toml` the games read. While a
  game runs, whether the launcher started it or not (its own shortcut, another launcher), they can
  only be looked at; they are read again when it ends. One value OpenGP does not understand in
  either file leaves the rest readable, as the games read it. A `controls.toml` that can't be read
  at all is set aside as `controls.toml.bad`, as the games set it aside, and the default controls
  are used; if it can't be set aside, the Controls page changes nothing until you restore the
  defaults.
- **Saves & data**: Mario Cards (hold, add, rename, copy, save as a file, delete), the game's own
  data (reset), backups of everything (back up, restore), screenshots and the last run's log.
- Before anything fails, a screen says what to do when OpenGP is opened from inside its zip, or
  from a package folder it cannot write to (such as Program Files). Opened where OpenGP isn't
  (Downloads, Applications, or `OpenGP.app` moved out of its package), the launcher says where to
  put it, and writes nothing there.
- Paths with any characters: on Windows the launcher works in a folder, and with a disc image,
  whose path has characters such as é, ü or 日本 (as in a user folder named José).
- macOS: the launcher runs on macOS 13 or later, as OpenGP does, and gives macOS its reason for
  asking for the camera, so a game it starts can use the webcam.

### Licences

- `THIRD-PARTY-NOTICES.md` lists the third-party work in a launcher, with its licences and
  notices: Qt 6, SDL 3, toml++, OpenGP's texture decoders ported from Dolphin, the M PLUS Rounded 1c
  typeface and SDL's scancode tables. It also says where the source code is, Qt's included.
- An OpenGP package carries these notices as `licenses/launcher-THIRD-PARTY-NOTICES.md`, with the
  texts they point to: Qt's LGPL (`licenses/Qt-LGPL-3.0.txt`) and the typeface's licence
  (`licenses/MPLUSRounded1c-OFL.txt`). On Linux it also has the notices of the libraries it carries
  for Qt: the xcb-util libraries' (`licenses/xcb-util-COPYING.txt`) and ICU's
  (`licenses/ICU-LICENSE.txt`).

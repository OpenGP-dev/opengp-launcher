cmake_minimum_required(VERSION 3.25)
# macOS 13 or later, as OpenGP's macOS package (other systems ignore it).
# Without it a build would not open on a macOS older than the one it was
# built on. Before project(), so it applies; -D overrides it.
set(CMAKE_OSX_DEPLOYMENT_TARGET "13.0" CACHE STRING "The oldest macOS the launcher runs on")
project(OpenGPLauncher VERSION 1.1.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WIN32)
  # Standard C functions (fopen etc.) are fine; don't nag about the _s variants.
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
endif()

option(LAUNCHER_BUILD_TESTS "Build the launcher's tests" ON)

# OpenGP: the submodule, or another checkout (to work on both at once). The
# launcher builds the OpenGP libraries it uses (settings, controls, disc
# images, the installer) as part of itself, so it reads and writes the same
# files the games do.
set(OPENGP_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/OpenGP" CACHE PATH "OpenGP's source tree")
if(NOT EXISTS "${OPENGP_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "OpenGP is not in ${OPENGP_SOURCE_DIR}: run `git submodule update --init`, "
                      "or set OPENGP_SOURCE_DIR to an OpenGP checkout.")
endif()
set(OPENGP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(OPENGP_BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(OPENGP_BUILD_VIDEO OFF CACHE BOOL "" FORCE)
set(OPENGP_BUILD_INPUT ON CACHE BOOL "" FORCE)
add_subdirectory(${OPENGP_SOURCE_DIR} opengp EXCLUDE_FROM_ALL)
get_directory_property(OPENGP_VERSION DIRECTORY ${OPENGP_SOURCE_DIR} DEFINITION PROJECT_VERSION)

# Where to look for OpenGP when the launcher is not in an installed package
# (development): this source tree, unless told otherwise.
set(LAUNCHER_DEV_HOME "${OPENGP_SOURCE_DIR}" CACHE PATH "The OpenGP folder a development build looks after")

# The news feed (news.toml, see docs/news.md); empty for none.
set(LAUNCHER_NEWS_URL "" CACHE STRING "The news feed the launcher shows (a news.toml URL)")
# OpenGP's services (OpenGP-dev/opengp-services): the Rankings tab reads the Internet Ranking there.
set(LAUNCHER_ONLINE_URL "https://api.opengp.officiallysp.net" CACHE STRING "OpenGP's online services")

# The latest release on GitHub, for updates (in an installed package): the
# launcher's, whose tag is its version and whose files are OpenGP's packages.
# Empty for none.
set(LAUNCHER_RELEASES_URL "https://api.github.com/repos/OpenGP-dev/opengp-launcher/releases/latest" CACHE STRING
    "The latest release (GitHub's API), for updates")
# Beta builds, for players who turn them on: OpenGP's own pre-releases, whose
# tags have four numbers (v1.1.2.1). Empty for none.
set(LAUNCHER_BETAS_URL "https://api.github.com/repos/OpenGP-dev/OpenGP/releases?per_page=10" CACHE STRING
    "OpenGP's releases (GitHub's API), for beta builds")

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Network)
qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(src)

if(LAUNCHER_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

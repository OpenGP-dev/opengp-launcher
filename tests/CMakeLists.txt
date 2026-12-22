add_executable(test_core test_core.cpp)
target_link_libraries(test_core PRIVATE launcher_core doctest tomlplusplus)
# OpenGP's CHD writer for tests (test_chd.h).
target_include_directories(test_core PRIVATE ${OPENGP_SOURCE_DIR}/tests)
add_test(NAME core COMMAND test_core)

# A stand-in for a game: restarts itself once (as a game does for its test
# menu), for the game process test.
add_executable(fake_game fake_game.cpp)
add_dependencies(test_core fake_game)
target_compile_definitions(test_core PRIVATE FAKE_GAME="$<TARGET_FILE:fake_game>")

# The updater (src/qt/updater.h), with files for GitHub's answers. Only on
# Linux: the packages it installs have a shell script for a launcher.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  qt_add_executable(test_updater test_updater.cpp)
  foreach(name updater launcher game_list art_maker)
    target_sources(test_updater PRIVATE ${PROJECT_SOURCE_DIR}/src/qt/${name}.cpp ${PROJECT_SOURCE_DIR}/src/qt/${name}.h)
  endforeach()
  target_include_directories(test_updater PRIVATE ${PROJECT_SOURCE_DIR}/src/qt)
  target_link_libraries(test_updater PRIVATE launcher_core doctest Qt6::Gui Qt6::Network Qt6::Qml)
  target_compile_definitions(test_updater PRIVATE LAUNCHER_VERSION="1.1.2" OPENGP_VERSION="1.1.2"
    LAUNCHER_RELEASES_URL="file://${CMAKE_CURRENT_BINARY_DIR}/updater/latest.json"
    LAUNCHER_BETAS_URL="file://${CMAKE_CURRENT_BINARY_DIR}/updater/betas.json"
    LAUNCHER_CMAKE="" LAUNCHER_MAKE_PROGRAM="")
  add_test(NAME updater COMMAND test_updater)
endif()

# The launcher itself, in a folder without OpenGP: it writes nothing there.
add_test(NAME no_home_writes_nothing
         COMMAND ${CMAKE_COMMAND} -DLAUNCHER=$<TARGET_FILE:opengp_launcher> -DDIR=${CMAKE_CURRENT_BINARY_DIR}/no_home
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/no_home_writes_nothing.cmake)
if(NOT APPLE AND NOT WIN32)
  set_tests_properties(no_home_writes_nothing PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

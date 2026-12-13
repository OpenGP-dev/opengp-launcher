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

# What is running (src/qt/game_run.h), with the stand-in as the game.
qt_add_executable(test_game_run test_game_run.cpp ${PROJECT_SOURCE_DIR}/src/qt/game_run.cpp
                  ${PROJECT_SOURCE_DIR}/src/qt/game_run.h)
target_link_libraries(test_game_run PRIVATE launcher_core doctest Qt6::Core)
add_dependencies(test_game_run fake_game)
target_compile_definitions(test_game_run PRIVATE FAKE_GAME="$<TARGET_FILE:fake_game>")
add_test(NAME game_run COMMAND test_game_run)

# Building a source tree's game (src/qt/game_build.h), with a stand-in for CMake.
add_executable(fake_cmake fake_cmake.cpp)
qt_add_executable(test_game_build test_game_build.cpp ${PROJECT_SOURCE_DIR}/src/qt/game_build.cpp
                  ${PROJECT_SOURCE_DIR}/src/qt/game_build.h)
target_link_libraries(test_game_build PRIVATE launcher_core doctest Qt6::Core)
add_dependencies(test_game_build fake_cmake)
target_compile_definitions(test_game_build PRIVATE LAUNCHER_CMAKE="$<TARGET_FILE:fake_cmake>" LAUNCHER_MAKE_PROGRAM="")
add_test(NAME game_build COMMAND test_game_build)

# The launcher itself, in a folder without OpenGP: it writes nothing there.
add_test(NAME no_home_writes_nothing
         COMMAND ${CMAKE_COMMAND} -DLAUNCHER=$<TARGET_FILE:opengp_launcher> -DDIR=${CMAKE_CURRENT_BINARY_DIR}/no_home
                 -P ${CMAKE_CURRENT_SOURCE_DIR}/no_home_writes_nothing.cmake)
if(NOT APPLE AND NOT WIN32)
  set_tests_properties(no_home_writes_nothing PROPERTIES ENVIRONMENT QT_QPA_PLATFORM=offscreen)
endif()

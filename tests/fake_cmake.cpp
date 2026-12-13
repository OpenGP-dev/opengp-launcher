// SPDX-License-Identifier: GPL-3.0-or-later
//
// A stand-in for CMake for test_game_build. The environment variable
// FAKE_CMAKE says how a step goes: "fail" prints a compiler's error and ends
// with 1; "slow" prints its progress and then stays until it is stopped;
// anything else prints its progress and ends with 0.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

int main() {
  const char* how = std::getenv("FAKE_CMAKE");
  const std::string mode = how ? how : "";
  if (mode == "fail") {
    std::printf("-- Configuring\nmain.cpp:1:1: error: no such thing\nninja: build stopped\n");
    return 1;
  }
  std::printf("[1/2] Building CXX object main.cpp.o\n[2/2] Linking CXX executable game\n");
  std::fflush(stdout);
  if (mode == "slow") {
    std::printf("slow\n");
    std::fflush(stdout);
    std::this_thread::sleep_for(std::chrono::minutes(2));
  }
  return 0;
}

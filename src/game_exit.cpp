#include "game_exit.hpp"

#include "win32/win_message.hpp"
#include "win32/windows_utils.hpp"

#include <cstdio>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <thread>

namespace ra2yrcpp::dll {

void request_game_exit(const char* exe_name) {
  using Clock = std::chrono::steady_clock;
  using namespace std::chrono_literals;
  constexpr int score_control_id = 0x6d1;
  const auto deadline = Clock::now() + 5s;
  bool found_process = false;
  while (Clock::now() < deadline) {
    windows_utils::ProcessWindows target;
    const auto pids = windows_utils::find_process_ids(exe_name);
    if (!pids.empty()) {
      found_process = true;
      target = windows_utils::find_process_windows(pids, score_control_id);
    }
    if (target.dialog != nullptr || target.main_window != nullptr) {
      const bool score = target.dialog != nullptr;
      const char* action = score ? "score dialog" : "main window";
      const BOOL queued =
          score ? PostMessageA(target.dialog, WM_COMMAND,
                               MAKEWPARAM(score_control_id, BN_CLICKED), 0)
                : PostMessageA(target.main_window, WM_SYSCOMMAND, SC_CLOSE, 0);
      if (queued) {
        std::fprintf(stderr, "%s: queued close for %s\n", exe_name, action);
      } else {
        std::fprintf(stderr, "%s: PostMessageA failed for %s (error %lu)\n",
                     exe_name, action, windows_utils::get_last_error());
      }
      return;
    }
    std::this_thread::sleep_until(std::min(deadline, Clock::now() + 100ms));
  }
  std::fprintf(stderr, "%s: shutdown deadline expired: no %s found\n", exe_name,
               found_process ? "game window" : "game process");
}

}  // namespace ra2yrcpp::dll

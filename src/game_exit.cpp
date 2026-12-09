#include "game_exit.hpp"

#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <cstdio>

#include <windows.h>

#include <tlhelp32.h>

#include <algorithm>
#include <chrono>
#include <thread>
#include <vector>

namespace ra2yrcpp::dll {
namespace {

std::vector<DWORD> find_process_ids(const char* exe_name) {
  std::vector<DWORD> pids;
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    return pids;
  }
  PROCESSENTRY32 pe{};
  pe.dwSize = sizeof(pe);
  if (Process32First(snapshot, &pe)) {
    do {
      if (_stricmp(pe.szExeFile, exe_name) == 0) {
        pids.push_back(pe.th32ProcessID);
      }
    } while (Process32Next(snapshot, &pe));
  }
  CloseHandle(snapshot);
  return pids;
}

struct ExitTarget {
  std::vector<DWORD> pids;
  HWND score_hwnd{nullptr};
  HWND main_hwnd{nullptr};
};

BOOL CALLBACK enum_score_child_windows(HWND child, LPARAM lparam) {
  auto* target = reinterpret_cast<ExitTarget*>(lparam);
  if (GetDlgItem(child, 0x6d1) != nullptr) {
    target->score_hwnd = child;
    return FALSE;
  }
  return TRUE;
}

BOOL CALLBACK enum_game_windows(HWND hwnd, LPARAM lparam) {
  auto* target = reinterpret_cast<ExitTarget*>(lparam);
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (std::find(target->pids.begin(), target->pids.end(), pid) ==
      target->pids.end()) {
    return TRUE;
  }
  if (GetDlgItem(hwnd, 0x6d1) != nullptr) {
    target->score_hwnd = hwnd;
    return FALSE;
  }
  EnumChildWindows(hwnd, enum_score_child_windows, lparam);
  if (target->score_hwnd != nullptr) {
    return FALSE;
  }
  if (target->main_hwnd == nullptr && IsWindowVisible(hwnd) &&
      GetWindow(hwnd, GW_OWNER) == nullptr) {
    target->main_hwnd = hwnd;
  }
  return TRUE;
}

}  // namespace

void request_game_exit(const char* exe_name) {
  using Clock = std::chrono::steady_clock;
  using namespace std::chrono_literals;
  const auto deadline = Clock::now() + 5s;
  bool found_process = false;
  while (Clock::now() < deadline) {
    ExitTarget target;
    target.pids = find_process_ids(exe_name);
    if (!target.pids.empty()) {
      found_process = true;
      EnumWindows(enum_game_windows, reinterpret_cast<LPARAM>(&target));
    }
    if (target.score_hwnd != nullptr || target.main_hwnd != nullptr) {
      const bool score = target.score_hwnd != nullptr;
      const char* action = score ? "score dialog" : "main window";
      const BOOL queued =
          score ? PostMessageA(target.score_hwnd, WM_COMMAND,
                               MAKEWPARAM(0x6d1, BN_CLICKED), 0)
                : PostMessageA(target.main_hwnd, WM_SYSCOMMAND, SC_CLOSE, 0);
      if (queued) {
        std::fprintf(stderr, "%s: queued close for %s\n", exe_name, action);
      } else {
        std::fprintf(stderr, "%s: PostMessageA failed for %s (error %lu)\n",
                     exe_name, action, GetLastError());
      }
      return;
    }
    std::this_thread::sleep_until(std::min(deadline, Clock::now() + 100ms));
  }
  std::fprintf(stderr, "%s: shutdown deadline expired: no %s found\n", exe_name,
               found_process ? "game window" : "game process");
}

}  // namespace ra2yrcpp::dll

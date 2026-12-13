#include "win32/windows_utils.hpp"

#include "utility/scope_guard.hpp"

#include <cstdint>
#include <cstring>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <direct.h>
#include <tlhelp32.h>

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace {

template <typename Visitor>
void for_each_process(Visitor visit) {
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snapshot == INVALID_HANDLE_VALUE) {
    return;
  }
  utility::scope_guard close_snapshot([snapshot] { CloseHandle(snapshot); });
  PROCESSENTRY32 entry{};
  entry.dwSize = sizeof(entry);
  if (Process32First(snapshot, &entry)) {
    do {
      if (!visit(entry)) {
        break;
      }
    } while (Process32Next(snapshot, &entry));
  }
}

struct WindowSearch {
  const std::vector<DWORD>& pids;
  int control_id;
  windows_utils::ProcessWindows result;
};

BOOL CALLBACK find_dialog(HWND hwnd, LPARAM lparam) {
  auto& search = *reinterpret_cast<WindowSearch*>(lparam);
  if (GetDlgItem(hwnd, search.control_id) != nullptr) {
    search.result.dialog = hwnd;
    return FALSE;
  }
  return TRUE;
}

BOOL CALLBACK enum_process_windows(HWND hwnd, LPARAM lparam) {
  auto& search = *reinterpret_cast<WindowSearch*>(lparam);
  DWORD pid = 0;
  GetWindowThreadProcessId(hwnd, &pid);
  if (std::find(search.pids.begin(), search.pids.end(), pid) ==
      search.pids.end()) {
    return TRUE;
  }
  if (!find_dialog(hwnd, lparam)) {
    return FALSE;
  }
  EnumChildWindows(hwnd, find_dialog, lparam);
  if (search.result.dialog != nullptr) {
    return FALSE;
  }
  if (search.result.main_window == nullptr && IsWindowVisible(hwnd) &&
      GetWindow(hwnd, GW_OWNER) == nullptr) {
    search.result.main_window = hwnd;
  }
  return TRUE;
}

}  // namespace

std::uintptr_t windows_utils::get_proc_address(std::string addr, void* module) {
  return reinterpret_cast<std::uintptr_t>(
      GetProcAddress(static_cast<HMODULE>(module), addr.c_str()));
}

std::string windows_utils::getcwd() {
  char buf[1024];
  _getcwd(buf, sizeof(buf));
  return std::string(buf);
}

int windows_utils::get_current_tid() {
  return static_cast<int>(GetCurrentThreadId());
}

bool windows_utils::is_current_process_name(const char* expected) {
  char buf[MAX_PATH] = {0};
  const DWORD len = GetModuleFileNameA(nullptr, buf, sizeof(buf));
  if (len == 0 || len >= sizeof(buf)) {
    return false;
  }
  const auto sep = std::string_view(buf, len).find_last_of("\\/");
  const char* base = sep == std::string_view::npos ? buf : buf + sep + 1;
  return _stricmp(base, expected) == 0;
}

std::vector<DWORD> windows_utils::find_process_ids(const char* exe_name) {
  std::vector<DWORD> pids;
  for_each_process([&](const PROCESSENTRY32& entry) {
    if (_stricmp(entry.szExeFile, exe_name) == 0) {
      pids.push_back(entry.th32ProcessID);
    }
    return true;
  });
  return pids;
}

DWORD windows_utils::get_parent_process_id(DWORD pid) {
  DWORD parent_pid = 0;
  for_each_process([&](const PROCESSENTRY32& entry) {
    if (entry.th32ProcessID != pid) {
      return true;
    }
    parent_pid = entry.th32ParentProcessID;
    return false;
  });
  return parent_pid;
}

windows_utils::ProcessWindows windows_utils::find_process_windows(
    const std::vector<DWORD>& pids, int control_id) {
  WindowSearch search{pids, control_id, {}};
  EnumWindows(enum_process_windows, reinterpret_cast<LPARAM>(&search));
  return search.result;
}

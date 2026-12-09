#include "constants.hpp"
#include "game_exit.hpp"
#include "logging.hpp"

#include <cstring>

#include <string>
#include <string_view>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace {

bool is_current_process_name(const char* expected) {
  char buf[MAX_PATH] = {0};
  const DWORD len = GetModuleFileNameA(nullptr, buf, sizeof(buf));
  if (len == 0 || len >= sizeof(buf)) {
    return false;
  }
  const auto sep = std::string_view(buf, len).find_last_of("\\/");
  const char* base = sep == std::string_view::npos ? buf : buf + sep + 1;
  return _stricmp(base, expected) == 0;
}

}  // namespace

// cppcheck-suppress unusedFunction
extern "C" __declspec(dllexport) void __stdcall exit_game(HWND, HINSTANCE,
                                                          LPSTR cmdline, int) {
  std::string exe_name = cmdline != nullptr ? cmdline : "";
  if (exe_name.size() >= 2 && exe_name.front() == '"' &&
      exe_name.back() == '"') {
    exe_name = exe_name.substr(1, exe_name.size() - 2);
  }
  if (!exe_name.empty()) {
    ra2yrcpp::dll::request_game_exit(exe_name.c_str());
  }
}

// cppcheck-suppress unusedFunction
int __stdcall DllMain(HANDLE hInstance, DWORD dwReason, LPVOID v) {
  (void)hInstance;
  (void)v;
  if (dwReason == DLL_PROCESS_ATTACH) {
    if (!is_current_process_name("rundll32.exe")) {
      (void)ra2yrcpp::logging::set_output_handle(cfg::LOG_FILE_NAME);
    }
  } else if (dwReason == DLL_PROCESS_DETACH) {
    ra2yrcpp::logging::close_output_handle();
  }
  return 1;
}

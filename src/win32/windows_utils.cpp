#include "win32/windows_utils.hpp"

#include <cstdint>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <direct.h>

#include <string>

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

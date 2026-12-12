#include "process.hpp"

#include <string>

#ifdef _WIN32
#include "win32/windows_utils.hpp"
#elif __linux__
#include <unistd.h>
#endif

int process::get_current_tid() {
#ifdef _WIN32
  return windows_utils::get_current_tid();
#elif __linux__
  return -1;
#else
#error Not implemented
#endif
}

std::string process::getcwd() {
#ifdef _WIN32
  return windows_utils::getcwd();
#elif __linux__
  char buf[1024];
  ::getcwd(buf, sizeof(buf));
  return std::string(buf);
#else
#error Not implemented
#endif
}

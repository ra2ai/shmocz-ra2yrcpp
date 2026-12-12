#include "constants.hpp"
#include "logging.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

// cppcheck-suppress unusedFunction
int __stdcall DllMain(HANDLE hInstance, DWORD dwReason, LPVOID v) {
  (void)hInstance;
  (void)v;
  if (dwReason == DLL_PROCESS_ATTACH) {
    (void)ra2yrcpp::logging::set_output_handle(cfg::LOG_FILE_NAME);
  } else if (dwReason == DLL_PROCESS_DETACH) {
    ra2yrcpp::logging::close_output_handle();
  }
  return 1;
}

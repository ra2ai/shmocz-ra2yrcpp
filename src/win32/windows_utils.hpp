#pragma once

#include <cstdint>

#include <string>
#include <vector>
#include <windef.h>

namespace windows_utils {

std::uintptr_t get_proc_address(std::string addr, void* module);
std::string getcwd();
int get_current_tid();
bool is_current_process_name(const char* expected);
std::vector<DWORD> find_process_ids(const char* exe_name);
DWORD get_parent_process_id(DWORD pid);

struct ProcessWindows {
  HWND dialog{nullptr};
  HWND main_window{nullptr};
};

// Stop at the first dialog containing the control, retaining the first
// visible, unowned top-level window seen along the way.
ProcessWindows find_process_windows(const std::vector<DWORD>& pids,
                                    int control_id);

}  // namespace windows_utils

#pragma once

#include <cstdint>

#include <string>

namespace windows_utils {

std::uintptr_t get_proc_address(std::string addr, void* module);
std::string getcwd();
int get_current_tid();

}  // namespace windows_utils

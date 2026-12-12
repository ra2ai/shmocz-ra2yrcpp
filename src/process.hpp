#pragma once

#include "types.h"

#include <string>

namespace process {

using thread_id_t = u32;

/// Return current thread id
int get_current_tid();
std::string getcwd();

}  // namespace process

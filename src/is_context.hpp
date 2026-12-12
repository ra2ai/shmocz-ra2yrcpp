#pragma once
#include "instrumentation_service.hpp"

#include <functional>
#include <string>

namespace is_context {

/// Create InstrumentationService instance and add both builtin commands and YR
/// specific commands.
ra2yrcpp::InstrumentationService* make_is(
    ra2yrcpp::InstrumentationService::Options O,
    std::function<std::string(ra2yrcpp::InstrumentationService*)> on_shutdown =
        nullptr);

};  // namespace is_context

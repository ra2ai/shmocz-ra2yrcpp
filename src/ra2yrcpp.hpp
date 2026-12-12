#pragma once
#include "config.hpp"
#include "instrumentation_service.hpp"

#include <memory>

namespace ra2yrcpp {

// Global ra2yrcpp instance
struct Main {
  ra2yrcpp::InstrumentationService* service_;
  std::unique_ptr<ra2yrcpp::config::Config> cfg_;
  void load_configuration(const char* config_path);
  void start_service();
  ra2yrcpp::config::Config& config();

  // Get global instance
  static Main* get();
};

}  // namespace ra2yrcpp

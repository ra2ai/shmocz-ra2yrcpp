#include "ra2yrcpp.hpp"

#include "instrumentation_service.hpp"
#include "is_context.hpp"
#include "logging.hpp"

#include <fstream>
#include <memory>
#include <string>

using namespace ra2yrcpp;

Main* Main::get() {
  static Main* I = nullptr;
  if (I == nullptr) {
    I = new Main();
  }
  return I;
}

void Main::load_configuration(const char* config_path) {
  std::ifstream ifs(config_path);
  std::string json((std::istreambuf_iterator<char>(ifs)),
                   std::istreambuf_iterator<char>());
  cfg_ = std::make_unique<ra2yrcpp::config::Config>(json);

  if (cfg_->c().log_filename.empty()) {
    ra2yrcpp::logging::close_output_handle();
    // TODO: Check errors
    (void)ra2yrcpp::logging::set_output_handle(nullptr);
  }
}

void Main::start_service() {
  if (service_ == nullptr) {
    InstrumentationService::Options o;
    o.server.allowed_hosts_regex = cfg_->c().allowed_hosts_regex;
    o.server.port = cfg_->c().port;
    o.server.max_connections = cfg_->c().max_connections;
    service_ = is_context::make_is(o);
  }
}

ra2yrcpp::config::Config& Main::config() { return *cfg_; }

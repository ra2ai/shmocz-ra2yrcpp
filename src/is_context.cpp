#include "is_context.hpp"

#include "commands_builtin.hpp"
#include "commands_game.hpp"
#include "commands_yr.hpp"
#include "instrumentation_service.hpp"

#include <functional>
#include <map>
#include <string>

ra2yrcpp::InstrumentationService* is_context::make_is(
    ra2yrcpp::InstrumentationService::Options O,
    std::function<std::string(ra2yrcpp::InstrumentationService*)> on_shutdown) {
  auto cmds = ra2yrcpp::commands_builtin::get_commands();
  for (auto& [name, fn] : commands_yr::get_commands()) {
    cmds[name] = fn;
  }
  for (auto& [name, fn] : ra2yrcpp::commands_game::get_commands()) {
    cmds[name] = fn;
  }
  auto* I = ra2yrcpp::InstrumentationService::create(
      O, std::map<std::string, ra2yrcpp::cmd_t::handler_t>(), on_shutdown,
      [cmds](auto* t) {
        for (auto& [name, fn] : cmds) {
          t->cmd_manager().add_command(name, fn);
        }
      });

  return I;
}

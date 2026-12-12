#include "ra2yrproto/commands_builtin.pb.h"
#include "ra2yrproto/commands_game.pb.h"
#include "ra2yrproto/commands_yr.pb.h"
#include "ra2yrproto/core.pb.h"
#include "ra2yrproto/ra2yr.pb.h"

#include "asio_utils.hpp"
#include "constants.hpp"
#include "multi_client.hpp"
#include "protocol/helpers.hpp"
#include "ra2yrcppcli.hpp"

#include <argparse/argparse.hpp>
#include <fmt/core.h>
#include <google/protobuf/descriptor.h>

#include <exception>
#include <iostream>
#include <memory>
#include <string>

using namespace ra2yrproto::commands;

auto get_client(std::string host, std::string port) {
  auto opt = multi_client::default_options;
  opt.host = host;
  opt.port = port;
  return std::make_unique<multi_client::AutoPollClient>(
      std::make_shared<ra2yrcpp::asio_utils::IOService>(), opt);
}

void list_commands() {
  for (const auto* descriptor :
       {ReadValue::descriptor(), GetSystemState::descriptor(),
        UnitOrder::descriptor()}) {
    const auto* file = descriptor->file();
    for (int i = 0; i < file->message_type_count(); i++) {
      fmt::print("{}\n", file->message_type(i)->full_name());
    }
  }
}

int main(int argc, char* argv[]) {
  argparse::ArgumentParser A(argv[0]);

  A.add_argument("-p", "--port")
      .help("port")
      .default_value(cfg::SERVER_PORT)
      .scan<'u', unsigned>();
  A.add_argument("-d", "--destination")
      .help("host")
      .default_value(std::string(cfg::SERVER_ADDRESS));
  A.add_argument("-l", "--list-commands")
      .help("list available commands")
      .default_value(false)
      .implicit_value(true);
  A.add_argument("-n", "--name").help("command to execute on the server");
  A.add_argument("-a", "--args")
      .default_value(std::string(""))
      .help("command args in json");

  argparse::ArgumentParser record_command("record");
  record_command.add_argument("--mode")
      .default_value(std::string("record"))
      .help("input file");
  record_command.add_argument("gzip").help("process gzip compressed file");
  record_command.add_argument("input-file").help("input file");

  A.add_subparser(record_command);

  A.parse_args(argc, argv);

  if (A.is_subcommand_used("record")) {
    const std::string input = record_command.get<std::string>("input-file");
    auto mode = record_command.get<std::string>("mode");
    if (mode == "record") {
      ra2yrcpp::protocol::dump_messages(input, ra2yrproto::ra2yr::GameState());
    } else if (mode == "traffic") {
      ra2yrcpp::protocol::dump_messages(input,
                                        ra2yrproto::ra2yr::TunnelPacket());
    }
    return 0;
  }

  if (A.get<bool>("list-commands")) {
    list_commands();
    return 0;
  }

  if (A.is_used("--name")) {
    auto client = get_client(A.get("--destination"),
                             std::to_string(A.get<unsigned>("--port")));
    try {
      auto response =
          ra2yrcppcli::send_command(client.get(), A.get("name"), A.get("args"));
      fmt::print("{}\n", ra2yrcpp::protocol::to_json(response));
    } catch (const std::exception& e) {
      std::cerr << "failed to send command: " << e.what() << std::endl;
      std::cerr << "use -l to see available commands" << std::endl;
    }
    return 0;
  }

  std::cerr << A << std::endl;
}

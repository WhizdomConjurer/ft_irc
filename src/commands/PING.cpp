#include"commands.hpp"
#include"networking.hpp"

void commands::PING(User& user, std::list<std::string> arguments) {
	networking::sendMessage(user.getFd(), {"PONG", "ircserv", arguments.front()});
}

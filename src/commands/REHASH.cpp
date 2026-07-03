#include"networking.hpp"
#include"commands.hpp"

void commands::REHASH(User& user, std::list<std::string> arguments) {
	server.loadConfig();
	networking::sendMessage(user.getFd(), {networking::RPL_REHASHING, user.nickname, "Reloading server config"});
	(void)arguments;
}

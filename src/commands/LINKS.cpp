#include"commands.hpp"
#include"networking.hpp"

void commands::LINKS(User& user, std::list<std::string> arguments) {
	networking::sendMessage(user.getFd(), {networking::RPL_LINKS, user.nickname, "localhost"});
	networking::sendMessage(user.getFd(), {networking::RPL_ENDOFLINKS, user.nickname});
	(void)arguments;
}

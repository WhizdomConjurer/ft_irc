#include"commands.hpp"
#include"networking.hpp"

void commands::VERSION(User& user, std::list<std::string> arguments) {
	networking::sendMessage(user.getFd(), {networking::RPL_VERSION, user.nickname,
		"ft_irc 9.1 (implementation of thudinh, reriebsc and ghodges)"});
	(void)arguments;
}

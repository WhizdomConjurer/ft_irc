#include"commands.hpp"
#include"networking.hpp"

static void addInfo(User& user, std::string info) {
	networking::sendMessage(user.getFd(), {networking::RPL_INFO, user.nickname, info});
}

void commands::INFO(User& user, std::list<std::string> arguments) {
	addInfo(user, "<ft_irc 9.1>");
	addInfo(user, "A penultimate group project of the 42 core curriculum, implemented with all bonuses.");
	addInfo(user, "Networking components: Gabriel Felix Hodges (ghodges)");
	addInfo(user, "User and Channel management: Thuy Nga Dinh (thudinh)");
	addInfo(user, "Bot: Rene Dirk Riebschläger (reriebsc)");
	networking::sendMessage(user.getFd(), {networking::RPL_ENDOFINFO, user.nickname});
	(void)arguments;
}

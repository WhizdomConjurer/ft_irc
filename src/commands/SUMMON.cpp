#include"commands.hpp"
#include"networking.hpp"

void commands::SUMMON(User& user, std::list<std::string> arguments) {
	std::list<std::string> replyArguments = {networking::RPL_SUMMONING, user.nickname};
	std::string replyString = "Summoning " + arguments.front();
	arguments.pop_front();
	std::cout << "\e[1;33m>> You have been summoned";
	if(!arguments.empty()) {
		std::string channel = " to " + arguments.front();
		std::cout << channel;
		replyString.append(channel);
	}
	std::cout << " by " << user.nickname << std::endl;
	replyArguments.push_back(replyString);
	networking::sendMessage(user.getFd(), replyArguments);
}

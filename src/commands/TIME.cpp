#include"commands.hpp"
#include"networking.hpp"
#include<ctime>

void commands::TIME(User& user, std::list<std::string> arguments) {
	std::time_t timeStamp = std::time(NULL);
	std::string timeString = std::asctime(std::localtime(&timeStamp));
	timeString.pop_back();
	networking::sendMessage(user.getFd(), {networking::RPL_TIME, user.nickname, "ircserv", timeString});
	(void)arguments;
}

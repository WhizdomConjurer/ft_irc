#include"commands.hpp"
#include"networking.hpp"

void commands::WALLOPS(User& user, std::list<std::string> arguments) {
	const std::unordered_map<int, User*>& operators = server.getServerOperators();
	for (const auto&[fd, userPtr] : operators) {
		commands::sendEcho(userPtr -> getFd());
	}
	(void)user;
	(void)arguments;
}
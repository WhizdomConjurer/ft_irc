#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "User.hpp"

namespace commands {


void AWAY(User& user, std::list<std::string> arguments) {
	std::string message;

	if (arguments.size() != 0)
	{
		while (arguments.size() != 0)
		{
			message.append(arguments.front());
			arguments.pop_front();
			message.append(" ");
		}
		message.pop_back();
		if (message.empty() || message.find_first_not_of(" ") == std::string::npos)
		{
			networking::sendMessage(
				user.getFd(),
				{networking::ERR_NEEDMOREPARAMS,
				user.nickname,
				"AWAY"}
			);
			return;
		}
		user.awayMessage = message;
		user.setStatus(IDLE);
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_AWAY,
				server.getName(),
				user.nickname,
				"You have been marked as being away"
			}
			// server.getName()
		);
	}
	else {
		user.awayMessage = "";
		user.setStatus(ONLINE);
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_UNAWAY,
				server.getName(),
				user.nickname,
				"You are no longer marked as being away"
			}
			// server.getName()
		);
	}
}
}

#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"


namespace commands {

void WHOWAS(User &user, std::list<std::string> arguments)
{
	// Parameters: [<server>] <nickmask> [<count>]
	std::string nickname = arguments.front();
	arguments.pop_front();
	User *oldUser = server.getUserByNickname(nickname);
	if (oldUser == NULL)
	{
		networking::sendMessage(
			user.getFd(),
			std::list<std::string>{networking::ERR_WASNOSUCHNICK,
			"There was no such nickname"}
		);
		networking::sendMessage(
			user.getFd(),
			{networking::RPL_ENDOFWHOWAS},
			"End of WHOWAS"
		);
	}
	else {
		if (oldUser->getStatus() != OFFLINE)
			return ;
		networking::sendMessage(
			user.getFd(),
			{networking::RPL_WHOISUSER,
				user.nickname, oldUser->nickname, oldUser->username, oldUser->hostname, "*",
				oldUser->realname
			}
		);
		networking::sendMessage(
			user.getFd(),
			{networking::RPL_WHOISSERVER,
				user.nickname, oldUser->nickname, server.getName(), ":<server info>"
			}
		);
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_ENDOFWHOIS,
				user.nickname, oldUser->nickname,
				"End of /WHOWAS"
			}
		);
	}
}
}

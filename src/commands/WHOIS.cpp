#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"


namespace commands {

std::string spaceSepString(std::list<std::string> list)
{
	if (list.empty())
		return "";
	std::string result = "";
	for (std::list<std::string>::iterator it=list.begin(); it != list.end(); ++it)
	{
		std::cout << "before" << std::endl;
		result.append(*it);
		std::cout << "after" << std::endl;
		result.append(",");
	}
	// remove the last comma
	result.erase(result.length() - 1);
	return result;
}

void WHOIS(User &user, std::list<std::string> arguments)
{
	// Parameters: [<server>] <nickmask>
	std::string nickname = arguments.front();
	arguments.pop_front();
	if (nickname.empty())
	{
		networking::sendMessage(
            user.getFd(),
            std::list<std::string>{networking::ERR_NONICKNAMEGIVEN, "WHOIS"}
        );
        return;
	}

	User *target = server.getUserByNickname(nickname);
	if (target != NULL)
	{
		networking::sendMessage(
			user.getFd(),
			{networking::RPL_WHOISUSER,
				user.nickname, target -> nickname,	target -> username, target -> hostname,
				target -> realname
			}
		);
		networking::sendMessage(
			user.getFd(),
			{networking::RPL_WHOISSERVER,
				user.nickname, target -> nickname,	server.getName(), ":<server info>"
			}
		);
		if (target -> isServerOperator())
		{
			networking::sendMessage(
				user.getFd(),
				{networking::RPL_WHOISOPERATOR,
					user.nickname, target -> nickname,	server.getName(),
					"is an IRC operator"
				}
			);
		}
		std::unordered_set<Channel*> channelSet = target -> getChannels();
		std::list<std::string> channelNameList;
		for (Channel* channel : channelSet) {
			channelNameList.push_back(channel -> getName());
		}
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_WHOISCHANNELS,
				user.nickname, target -> nickname,
				spaceSepString(channelNameList),
			}
		);
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_ENDOFWHOIS,
				user.nickname, target -> nickname,
				"End of /WHOIS list"
			}
		);
		return;
	}
	networking::sendMessage(
		user.getFd(),
		{ networking::ERR_NOSUCHNICK, "WHOIS"}
	);
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ENDOFWHOIS,
			user.nickname, "End of /WHOIS list"
		}
	);

}
}

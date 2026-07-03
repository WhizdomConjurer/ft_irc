#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include <exception>

using namespace std;

// Helper function for sending end marker
// e.g. 315 <user> <mask> :End of /WHO list
std::string createStatus(User *user)
{
	std::string status;
	if (user -> getStatus() == ONLINE)
		status.append("H");
	else
		status.append("G");
	if (user -> isServerOperator())
		status.append("*");
	return status;
}

void sendTargetInfo(User& user, std::unordered_map<int, User*> userMap)
{
	std::string channelString;
	if (user.getChannels().size() == 0)
		channelString = "*";
	else
	{
		std::unordered_set<Channel*>::const_iterator it = user.getChannels().begin();
		Channel* ch = *it;
		channelString = ch -> getName();
	}

	for (const auto& [fd, target] : userMap)
	{
		std::string status = createStatus(target);
		std::string postfix = "0 " + target -> realname;
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_WHOREPLY,
				user.nickname,
				channelString,
				target -> username,
				target -> hostname,
				server.getName(),
				status,
				postfix
			}
		);
	}
}

static void sendEndMarker(User &user, string &mask)
{
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ENDOFWHO,
			user.nickname,
			mask,
			"End of /WHO list"
		},
		server.getName()
	);
}

static void listAll(User &user, bool opflag)
{
	std::unordered_map<int, User*> userMap;
	if (opflag)
		userMap = server.getServerOperators();
	else
		userMap = server.getUsers();

	sendTargetInfo(user, userMap);
	std::string marker = "*";
	sendEndMarker(user, marker);
}

namespace commands {

void WHO(User &user, list<string> arguments)
{
	// WHO with no arguments
	// list everyone in the server
	// should have the same function with WHO *
	std::string channelString;
	if (user.getChannels().size() == 0)
		channelString = "*";
	else
	{
		std::unordered_set<Channel*>::const_iterator it = user.getChannels().begin();
		Channel* ch = *it;
		channelString = ch -> getName();
	}

	if (arguments.size() == 0)
	{
		std::cout << "this seems never reached" <<std::endl;
		listAll(user, false);
		return ;
	}
	// MARK: List all server operator
	string mask = arguments.front();
	arguments.pop_front();
	if (mask == "o")
	{
		listAll(user, true);
		return ;
	}

	bool opflag = false;
	if (!arguments.empty())
	{
		const string flag = arguments.front();
		arguments.pop_front();
		if (flag == "o")
			opflag = true;
	}
	if (mask == "*" || mask == "0") {
		listAll(user, opflag);
		return ;
	}
	// MARK: Search in a particular channel
	if (mask.at(0) == '#' || mask.at(0) == '&')
	{
		Channel* channel;
		try {
			std::cout << mask << std::endl;
			channel = server.getChannels().at(mask);
		}
		catch (out_of_range const &e)
		{
			networking::sendMessage(
				user.getFd(),
				{
					networking::ERR_NOSUCHCHANNEL,
					user.nickname,
					mask,
					"No such nick/channel"
				},
				server.getName()
			);
			return ;
		}

		std::unordered_set<User*> usersInChannel;
		if (opflag)
			usersInChannel = channel -> getOperators();
		else
			usersInChannel = channel -> getMembers();
		for (User* target : usersInChannel)
		{
			std::string status = createStatus(target);
			if (channel -> isChannelOperator(target))
				status.append("@");
			std::string postfix = "0 " + target -> realname;
			networking::sendMessage(
				user.getFd(),
				{
					networking::RPL_WHOREPLY,
					user.username, channel -> getName(),
					target -> username,  target -> hostname,
					server.getName(), target -> nickname,
					status, postfix
				}
				// server.getName()
			);
		}

		sendEndMarker(user, mask);
	}
	else
	{
		//std::cout << "here" <<std::endl;
		// search name should be compatible with wildcards
		std::unordered_map<int, User*> possibleUsers;
		if (mask.find('*') != string::npos)
		{
			// create a list of name contain this string
			std::unordered_map<int, User*> userMap;
			if (opflag)
				userMap = server.getServerOperators();
			else
				userMap = server.getUsers();
			for (const auto&[fd, u] : userMap)
			{

				if (u -> username.find(mask) != string::npos)
					possibleUsers.insert({u -> getFd(), u});
			}
		}
		else
		{
			User* u = server.getUserByNickname(mask);
			possibleUsers.insert({u -> getFd(), u});
		}
		sendTargetInfo(user, possibleUsers);
		sendEndMarker(user, mask);
	}
}

}

#include"commands.hpp"
#include"networking.hpp"
#include "fileTransfer.hpp"


void commands::PRIVMSG(User& user, std::list<std::string> arguments) {
	std::string receivers = arguments.front();
	arguments.pop_front();
	std::string message = arguments.front();
	std::list<std::string> receiverList = splitArgument(receivers);
	auto currentReceiver = receiverList.begin();
	while(currentReceiver != receiverList.end()) {
		if(currentReceiver -> at(0) == '#' || currentReceiver -> at(0) == '&') {
			std::string channelName = *currentReceiver;
			std::unordered_map<std::string, Channel*>& channels = server.getChannels();
			std::unordered_map<std::string, Channel*>::iterator channelIterator = channels.find(channelName);
			if(channelIterator != channels.end()) {
				if (!server.isUserOnChannel(&user, channelIterator -> second))
				{
					networking::sendMessage(
					user.getFd(),
					{
						networking::ERR_CANNOTSENDTOCHAN,
						user.nickname,
						channelIterator -> second -> getName(),
					},
					server.getName());
					currentReceiver++;
					continue;
				}
				const std::unordered_set<User*>& members = channelIterator -> second -> getMembers();
				for (User* member : members) {
					if(member -> nickname != user.nickname)
						commands::sendEcho(member -> getFd());
				}
			}
		} else {
			User* receivingUser = server.getUserByNickname(*currentReceiver);
			if(receivingUser != NULL && receivingUser -> getStatus() != OFFLINE) {
				if (receivingUser->isAway())
				{
					networking::sendMessage(
						user.getFd(),
						{networking::RPL_YOUREOPER,
							user.nickname,
							receivingUser->nickname,
							receivingUser->awayMessage,
						},
						server.getName()
					);
				}
				commands::sendEcho(receivingUser -> getFd());
			} else {
				networking::sendMessage(user.getFd(), {networking::ERR_NOSUCHNICK, user.nickname, *currentReceiver});
			}
		}
		currentReceiver++;
	}
}

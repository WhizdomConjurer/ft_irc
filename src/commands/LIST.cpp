#include"commands.hpp"
#include"networking.hpp"

void commands::LIST(User& user, std::list<std::string> arguments) {
	networking::sendMessage(user.getFd(), {networking::RPL_LISTSTART, user.nickname});
	if(arguments.empty()) {
		std::unordered_map<std::string, Channel*>& channels = server.getChannels();
		for (const auto& [name, channelPtr] : channels) {
			networking::sendMessage(
				user.getFd(), 
				{
					networking::RPL_LIST,
					user.nickname,
					channelPtr -> getName(),
					std::to_string(channelPtr -> getMembers().size()),
					channelPtr ->getTopic()
				}
			);
		}
	} else {
		std::list<std::string> channelList = splitArgument(arguments.front());
		std::list<std::string>::iterator channelNameIterator = channelList.begin();
		while(channelNameIterator != channelList.end()) {
			Channel* channel = server.getChannelByName(*channelNameIterator);
			if(channel == NULL) {
				networking::sendMessage(user.getFd(), {networking::ERR_NOSUCHCHANNEL, user.nickname, *channelNameIterator});
			} else {
				networking::sendMessage(user.getFd(), {networking::RPL_LIST, user.nickname, channel -> getName(), std::to_string(channel -> getMembers().size()), channel -> getTopic()});
			}
			channelNameIterator++;
		}
	}
	networking::sendMessage(user.getFd(), {networking::RPL_LISTEND, user.nickname});
}

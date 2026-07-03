#include"commands.hpp"
#include"networking.hpp"

void commands::PART(User& user, std::list<std::string> arguments) {
	std::list<std::string> channelList = splitArgument(arguments.front());
	std::list<std::string>::iterator channelNameIterator = channelList.begin();
	std::unordered_map<std::string, Channel*>& channels = server.getChannels();
	while(channelNameIterator != channelList.end()) {
		if(checkChannelNameValidity(*channelNameIterator, user)) {
			std::unordered_map<std::string, Channel*>::iterator channelIterator = channels.find(*channelNameIterator);
			Channel* ch = channelIterator -> second;
			std::unordered_set<Channel*> userChannels = user.getChannels();
			if(channelIterator == channels.end()) {
				networking::sendMessage(user.getFd(), {networking::ERR_NOSUCHCHANNEL, user.nickname, *channelNameIterator});
			} else if(userChannels.find(ch) == userChannels.end()) {
				networking::sendMessage(user.getFd(), {networking::ERR_NOTONCHANNEL, user.nickname, "You are not on this channel"});
			} else {
				arguments.push_front("PART");
				server.broadcast(*channelNameIterator, user, arguments, user.nickname);
				user.leaveChannel(*ch);
				if (ch -> getMembers().size() == 0 && ch -> getOperators().size() == 0)
					server.removeChannel(channelIterator -> first);
			}
		} else {
			networking::sendMessage(user.getFd(), {networking::ERR_NOSUCHCHANNEL, user.nickname, *channelNameIterator});
		}
		channelNameIterator++;
	}
	std::cout << "PART number channels: " << server.getChannels().size() << std::endl;
}

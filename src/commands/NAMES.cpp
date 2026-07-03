#include"commands.hpp"
#include"networking.hpp"

static void sendNameReplyForChannel(User& user, Channel& channel) {
	std::list<std::string> arguments = {networking::RPL_NAMREPLY, user.nickname, channel.getName()};
	const std::unordered_set<User*>& members = channel.getMembers();
	std::unordered_set<User*>::const_iterator memberIterator = members.begin();
	std::string nicknames;
	while(true) {
		nicknames.append((*memberIterator) -> nickname);
		memberIterator++;
		if(memberIterator == members.end())
			break;
		nicknames.append(" ");
	}
	arguments.push_back(nicknames);
	networking::sendMessage(user.getFd(), arguments);
}

void commands::NAMES(User& user, std::list<std::string> arguments) {
	if(arguments.empty()) {
		std::unordered_map<std::string, Channel*>& channels = server.getChannels();
		std::unordered_map<std::string, Channel*>::iterator channelIterator = channels.begin();
		while(channelIterator != channels.end()) {
			sendNameReplyForChannel(user, *(channelIterator -> second));
			networking::sendMessage(user.getFd(), {networking::RPL_ENDOFNAMES, user.nickname, channelIterator -> second -> getName()});
			channelIterator++;
		}
	} else {
		std::list<std::string> channelList = splitArgument(arguments.front());
		std::list<std::string>::iterator channelNameIterator = channelList.begin();
		while(channelNameIterator != channelList.end()) {
			Channel* channel = server.getChannelByName(*channelNameIterator);
			if(channel != NULL)
				sendNameReplyForChannel(user, *channel);
			networking::sendMessage(user.getFd(), {networking::RPL_ENDOFNAMES, user.nickname, *channelNameIterator});
			channelNameIterator++;
		}
	}
}

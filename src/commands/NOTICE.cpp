#include"commands.hpp"
#include"networking.hpp"

void commands::NOTICE(User& user, std::list<std::string> arguments) {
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
				Channel* ch = channelIterator -> second;
				const std::unordered_set<User*>& members = ch -> getMembers();
				for (User* u : members) {
					if(u -> nickname != user.nickname)
						commands::sendEcho(u -> getFd());
				}
			}
		} else {
			User* receivingUser = server.getUserByNickname(*currentReceiver);
			if(receivingUser != NULL) {
				commands::sendEcho(receivingUser -> getFd());
			}
		}
		currentReceiver++;
	}
}
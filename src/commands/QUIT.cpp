#include"commands.hpp"
#include"networking.hpp"
#include<cassert>
#include<unistd.h>

void commands::QUIT(User& user, std::list<std::string> arguments) {
	std::string quitMessage = "has left";
	if(!arguments.empty())
	quitMessage = arguments.front();
	const std::unordered_map<int, User*>& userMap = server.getUsers();
	for(const auto&[fd, userPtr] : userMap ) {
		networking::sendMessage(userPtr -> getFd(), {"QUIT", quitMessage}, user.nickname);
	}
	networking::sendMessage(user.getFd(), {"ERROR", "Disconnecting"});
	user.setStatus(OFFLINE);
	std::unordered_set<Channel*> channels = user.getChannels();
	for (Channel* ch : channels) {
		user.leaveChannel(*ch);
		if (ch -> getMembers().size() == 0 && ch -> getOperators().size() == 0)
			server.removeChannel(ch->getName());
	}
	user.setOperatorStatus(false);
	user.removeMode('o');
	networking::disconnectClient(user.getFd());
	user.detach();
}

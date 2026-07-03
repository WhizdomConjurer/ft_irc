#include"commands.hpp"
#include"networking.hpp"

void commands::KILL(User& user, std::list<std::string> arguments) {
	User* victim = server.getUserByNickname(arguments.front());
	if(victim == NULL)
		return;
	if(user.getFd() == 0)
		return;
	arguments.pop_front();
	commands::sendEcho(victim -> getFd());
	const std::unordered_set<Channel*>& channels = victim -> getChannels();
	for (Channel* ch : channels) {
		server.broadcast(ch -> getName(), user, {"QUIT", "Killed by " + user.nickname + " for the following reason: " + arguments.front()}, user.nickname);
	}
	int clientSocket = victim -> getFd();
	user.setStatus(OFFLINE);
	for (Channel* ch : user.getChannels()) {
		user.leaveChannel(*ch);
		if (ch -> getMembers().size() == 0 && ch -> getOperators().size() == 0)
			server.removeChannel(ch->getName());
	}
	user.setOperatorStatus(false);
	user.removeMode('o');
	// server.removeUser(*victim);
	networking::disconnectClient(clientSocket);
	user.detach();
}

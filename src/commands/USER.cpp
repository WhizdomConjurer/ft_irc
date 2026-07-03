#include"networking.hpp"
#include"commands.hpp"
#include"config.hpp"
#include<cassert>

void commands::USER(User& user, std::list<std::string> arguments) {
	if(!user.realname.empty() && !user.username.empty() && user.getStatus() != OFFLINE) {
		networking::sendMessage(user.getFd(), {networking::ERR_ALREADYREGISTRED, user.nickname});
		return;
	}
	if (user.nickname.empty())
	{
		networking::sendMessage(user.getFd(), {networking::ERR_NONICKNAMEGIVEN});
		return;
	}
	auto currentArgument = arguments.begin();
	user.username = *currentArgument;
	// Skip to <realname> argument, our server has no use for the prior ones
	currentArgument++;
	currentArgument++;
	currentArgument++;
	user.realname = *currentArgument;
	const config::list_t* motdList = &server.getConfig();
	assert(motdList != NULL);
	const config::node_t* motdNode = config::getNodeById(&server.getConfig(), "motd");
	if(motdNode == NULL || motdNode -> list == NULL || motdNode -> list -> size() < 2) {
		networking::sendMessage(user.getFd(), {networking::ERR_NOMOTD, user.nickname, "Unable to load motd from config.txt"});
	} else {
		config::list_t::iterator listIterator = motdNode -> list -> begin();
		listIterator++;
		networking::sendMessage(user.getFd(), {networking::RPL_MOTDSTART, user.nickname});
		networking::sendMessage(user.getFd(), {networking::RPL_MOTD, user.nickname, listIterator -> string});
		networking::sendMessage(user.getFd(), {networking::RPL_ENDOFMOTD, user.nickname});
		user.setStatus(ONLINE);
	}
}

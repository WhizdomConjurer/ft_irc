#include"commands.hpp"
#include"networking.hpp"

void commands::ISON(User& user, std::list<std::string> arguments) {
	std::list<std::string>::iterator currentArgument = arguments.begin();
	std::string nicknameList;
	while(true) {
		nicknameList.append(*currentArgument);
		currentArgument++;
		if(currentArgument == arguments.end())
			break;
		nicknameList.append(" ");
	}
	size_t index = 0;
	while(index < nicknameList.length()) {
		size_t nextIndex = nicknameList.find(" ", index);
		std::string nickname = nicknameList.substr(index, nextIndex - index);
		nextIndex = nicknameList.find_first_not_of(" ", nextIndex);
		if(server.getUserByNickname(nickname) == NULL)
			nicknameList.erase(index, nextIndex - index);
		else
			index = nextIndex;
	}
	networking::sendMessage(user.getFd(), {networking::RPL_ISON, user.nickname, nicknameList});
}

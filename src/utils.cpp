#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include "networking.hpp"
#include <regex>

using namespace std;

bool isValidChannelName(string name) {
	if(name.length() > 200)
		return false;
	if(name.at(0) != '&' && name.at(0) != '#')
		return false;
	string::iterator nameIterator = name.begin() + 1;
	while(nameIterator != name.end()) {
		if(isspace(*nameIterator) || *nameIterator == 7 || *nameIterator == ',')
			return false;
		nameIterator++;
	}
	return true;
}

bool isValidNickname(string name) {
	// string allowedCharacters = "[]{}\\|^`-_";
	// if(name.length() > 9)
	// 	return false;
	// if(name.find_first_of(' ') != string::npos)
	// 	return false;
	// if (name.at(0) >= '0' && name.at(0) <= '9')
	// 	return false;
	// string::iterator it;
	std::regex nicknameRegex("^[A-Za-z\\[\\]\\\\`^{}_][A-Za-z0-9\\-\\[\\]\\\\`^{}_]{0,8}$");
	if (!regex_match(name, nicknameRegex))
		return false;
	// while(nameIterator != name.end()) {
	// 	if(isspace(*nameIterator) || *nameIterator == 7 || *nameIterator == ',')
	// 		return false;
	// 	nameIterator++;
	// }
	return true;
}

void sendNeedMoreParams(User &user, const std::string &cmd)
{
	networking::sendMessage(
		user.getFd(),
		{ networking::ERR_NEEDMOREPARAMS, user.nickname, cmd }
	);
}

// void sendErrorNoSuchNick(User &user, )

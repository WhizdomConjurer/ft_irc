#include"commands.hpp"
#include"networking.hpp"
#include<cassert>

void commands::USERHOST(User& user, std::list<std::string> arguments) {
	std::list<std::string>::iterator currentArgument = arguments.begin();
	std::string replyString;
	while(currentArgument != arguments.end()) {
		User* hostUser = server.getUserByNickname(*currentArgument);
		if(hostUser != NULL) {
			replyString.append(*currentArgument);
			if(hostUser -> isServerOperator())
				replyString.append("*");
			if(hostUser -> getFd() == 0)
				replyString.append("*");
			replyString.append("=");
			//int status = hostUser -> getStatus();
			//if(status == ONLINE)
			//	replyString.append("+");
			//else if(status == OFFLINE)
			//	replyString.append("-");
			//else
			//	assert(status == ONLINE || status == OFFLINE); // Any status aside from online or offline doesn't make sense
			replyString.append(std::to_string(hostUser -> getFd()));
		}
		currentArgument++;
		if(currentArgument == arguments.end())
			break;
		replyString.append(" ");
	}
	(void)user;
}
#include"commands.hpp"
#include"networking.hpp"
#include<ctime>

static void appendTimeUnit(std::string& replyString, int amount, std::string name) {
	if(amount > 0) {
		replyString += std::to_string(amount);
		replyString += " " + name + " ";
	}
}

void commands::STATS(User& user, std::list<std::string> arguments) {
	std::string query = arguments.front();
	switch(query.at(0)) {
		case 'i':
			networking::sendMessage(user.getFd(), {networking::RPL_STATSILINE, user.nickname, user.hostname, user.hostname});
			break;
		case 'm':
			{
				std::map<std::string, command_properties_t>::const_iterator commandIterator = commandTable.begin();
				while(commandIterator != commandTable.end()) {
					networking::sendMessage(user.getFd(), {networking::RPL_STATSCOMMANDS, user.nickname, commandIterator -> first});
					commandIterator++;
				}
			}
			break;
		case 'u':
			{
				std::time_t timeStamp = std::time(NULL) - server.startTime;
				struct tm uptime = *std::localtime(&timeStamp);
				std::string replyString = "Uptime: ";
				appendTimeUnit(replyString, uptime.tm_yday, "days");
				appendTimeUnit(replyString, uptime.tm_hour - 1, "hours");
				appendTimeUnit(replyString, uptime.tm_min, "minutes");
				appendTimeUnit(replyString, uptime.tm_sec, "seconds");
				networking::sendMessage(user.getFd(), {networking::RPL_STATSUPTIME, user.nickname, replyString});
			}
			break;
	}
	networking::sendMessage(user.getFd(), {networking::RPL_ENDOFSTATS, user.nickname, "End of " + query.substr(0, 1) + " query"});
}

#include"commands.hpp"
#include"networking.hpp"
#include<cassert>

namespace commands {

	const std::map<std::string, command_properties_t> commandTable {
		{"PASS",     (command_properties_t) {1, false, false, EXECUTION_MEDIUM_USER, commands::PASS}},
		{"NICK",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_USER, commands::NICK}},
		{"USER",     (command_properties_t) {4, true,  false, EXECUTION_MEDIUM_USER, commands::USER}},
		{"OPER",     (command_properties_t) {2, true,  false, EXECUTION_MEDIUM_USER, commands::OPER}},
		{"QUIT",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_USER, commands::QUIT}},
		{"JOIN",     (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::JOIN}},
		{"PART",     (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::PART}},
		{"MODE",     (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::MODE}},
		{"TOPIC",    (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::TOPIC}},
		{"NAMES",    (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::NAMES}},
		{"LIST",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::LIST}},
		{"INVITE",   (command_properties_t) {2, true,  false, EXECUTION_MEDIUM_USER, commands::INVITE}},
		{"KICK",     (command_properties_t) {2, true,  false, EXECUTION_MEDIUM_BOTH, commands::KICK}},
		{"VERSION",  (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::VERSION}},
		{"STATS",    (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_BOTH, commands::STATS}},
		{"LINKS",    (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_USER, commands::LINKS}},
		{"TIME",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::TIME}},
		{"TRACE",    (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_USER, commands::TRACE}},
		{"ADMIN",    (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_USER, commands::ADMIN}},
		{"INFO",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::INFO}},
		{"PRIVMSG",  (command_properties_t) {2, true,  false, EXECUTION_MEDIUM_BOTH, commands::PRIVMSG}},
		{"NOTICE",   (command_properties_t) {2, true,  false, EXECUTION_MEDIUM_BOTH, commands::NOTICE}},
		{"WHO",      (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::WHO}},
		{"WHOIS",    (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_BOTH, commands::WHOIS}},
		// {"WHOWAS",   (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_BOTH, commands::WHOWAS}},
		{"KILL",     (command_properties_t) {2, true,  true,  EXECUTION_MEDIUM_BOTH, commands::KILL}},
		{"PING",     (command_properties_t) {1, false, false, EXECUTION_MEDIUM_BOTH, commands::PING}},
		{"AWAY",     (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_BOTH, commands::AWAY}},
		{"REHASH",   (command_properties_t) {0, true,  true,  EXECUTION_MEDIUM_BOTH, commands::REHASH}},
		{"SUMMON",   (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::SUMMON}},
		{"WALLOPS",  (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_BOTH, commands::WALLOPS}},
		{"USERHOST", (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::USERHOST}},
		{"ISON",     (command_properties_t) {1, true,  false, EXECUTION_MEDIUM_USER, commands::ISON}},
		{"FILTER",   (command_properties_t) {0, true,  false, EXECUTION_MEDIUM_CONSOLE, commands::FILTER}},
	};

	static std::list<std::string> echoArguments;
	static std::string echoNickname = "-none";

	void executeCommand(int clientSocket, std::list<std::string> arguments, std::string address) {
		echoArguments = arguments;
		std::string commandName = arguments.front();
		std::string::iterator commandNameIterator = commandName.begin();
		while(commandNameIterator != commandName.end()) {
			*commandNameIterator = std::toupper(*commandNameIterator);
			commandNameIterator++;
		}
		auto iterator = commandTable.find(commandName);
		arguments.pop_front();
		const command_properties_t* properties = NULL;
		if(iterator != commandTable.end())
			properties = &iterator -> second;
		User* user = server.getUserByFd(clientSocket);
		// User auxiliaryUser(clientSocket, "none", "none");
		// auxiliaryUser.hostname = address;
		if(properties == NULL) {
			networking::sendMessage(clientSocket, {networking::ERR_UNKNOWNCOMMAND, "unknown", "Unknown command " + commandName});
			return;
		}
		if(user == NULL) {
			User* newUser = new User(clientSocket, "", "");
			newUser->hostname = address;
			user = newUser;
			// if (commandName != "PASS" && commandName != "NICK" && commandName != "USER") {
			if(properties -> requiresRegistration) {
				networking::sendMessage(clientSocket, {networking::ERR_NOTREGISTERED, user -> nickname, "Registration required for " + commandName});
				networking::disconnectClient(clientSocket);
				return;
			}
		}
		else {
			user -> setFd(clientSocket);
			user -> hostname = address;
		}
		// Some commands only work with actual users, some only work with the console
		// This property is called "execution medium" which is verified here
		if(!(((user -> getFd() == 0) + 1) & properties -> executionMedium)) {
			networking::sendMessage(clientSocket, {networking::ERR_UNKNOWNCOMMAND, user -> nickname, "Invalid execution medium for " + commandName});
			return;
		}
		if(properties -> requiresPrivileges && !user -> isServerOperator()) {
			networking::sendMessage(clientSocket, {networking::ERR_NOPRIVILEGES, user -> nickname, "Insufficient privileges for " + commandName});
			return;
		}
		if(arguments.size() < properties -> argumentCount) {
			networking::sendMessage(clientSocket, {networking::ERR_NEEDMOREPARAMS, user -> nickname,
				"Insufficient parameters for " + commandName + " expected at least " + std::to_string(properties -> argumentCount) + ", got " + std::to_string(arguments.size())});
			return;
		}
		echoNickname = user -> nickname;
		properties -> execute(*user, arguments);
		echoNickname = "-none";
		return;
	}

	std::list<std::string> splitArgument(std::string argument) {
		std::list<std::string> subList;
		while(true) {
			size_t nextComma = argument.find(",");
			if(nextComma == std::string::npos) {
				subList.push_back(argument);
				return subList;
			}
			subList.push_back(argument.substr(0, nextComma));
			argument.erase(nextComma);
		}
	}

	void sendEcho(int clientSocket) {
		assert(echoNickname != "-none"); // There is nothing to echo
		networking::sendMessage(clientSocket, echoArguments, echoNickname);
	}

	bool checkChannelNameValidity(std::string name, User& user) {
		if((name.at(0) != '#' && name.at(0) != '&')
			|| name.find(' ') != std::string::npos
			|| name.find(7) != std::string::npos
			|| name.find(',') != std::string::npos) {
			networking::sendMessage(user.getFd(), {networking::ERR_NOSUCHCHANNEL, user.nickname, name});
			return false;
		}
		return true;
	}
};

#ifndef COMMANDS_HPP
	#define COMMANDS_HPP
	#include<list>
	#include<string>
	#include<map>
	#include"Server.hpp"
	#include"User.hpp"
	#define IRC_COMMAND(name) void name(User& user, std::list<std::string> arguments)

extern Server server;

namespace commands {
	enum {
		EXECUTION_MEDIUM_USER = 1,
		EXECUTION_MEDIUM_CONSOLE = 2,
		EXECUTION_MEDIUM_BOTH = 3
	};

	typedef struct {
		size_t argumentCount;
		bool requiresRegistration;
		bool requiresPrivileges;
		int executionMedium;
		void (*execute)(User& user, std::list<std::string> arguments);
	} command_properties_t;

	extern const std::map<std::string, command_properties_t> commandTable;

	void executeCommand(int clientSocket, std::list<std::string> arguments, std::string address);
	std::list<std::string> splitArgument(std::string argument);
	void sendEcho(int clientSocket);
	bool checkChannelNameValidity(std::string name, User& user);

	IRC_COMMAND(PASS);
	IRC_COMMAND(NICK);
	IRC_COMMAND(USER);
	IRC_COMMAND(OPER);
	//IRC_COMMAND(SERVER); Not supported
	IRC_COMMAND(QUIT);
	//IRC_COMMAND(SQUIT); Not supported
	IRC_COMMAND(JOIN);
	IRC_COMMAND(PART);
	IRC_COMMAND(MODE);
	IRC_COMMAND(TOPIC);
	IRC_COMMAND(NAMES);
	IRC_COMMAND(LIST);
	IRC_COMMAND(INVITE);
	IRC_COMMAND(KICK);
	IRC_COMMAND(VERSION);
	IRC_COMMAND(STATS);
	IRC_COMMAND(LINKS);
	IRC_COMMAND(TIME);
	//IRC_COMMAND(CONNECT); Not supported
	IRC_COMMAND(TRACE);
	IRC_COMMAND(ADMIN);
	IRC_COMMAND(INFO);
	IRC_COMMAND(PRIVMSG);
	IRC_COMMAND(NOTICE);
	IRC_COMMAND(WHO);
	IRC_COMMAND(WHOIS);
	IRC_COMMAND(WHOWAS);
	IRC_COMMAND(KILL);
	IRC_COMMAND(PING);
	IRC_COMMAND(PONG);
	IRC_COMMAND(ERROR);
	IRC_COMMAND(AWAY);
	IRC_COMMAND(REHASH);
	//IRC_COMMAND(RESTART); Not supported for security reasons
	IRC_COMMAND(SUMMON);
	IRC_COMMAND(WALLOPS);
	IRC_COMMAND(USERHOST);
	IRC_COMMAND(ISON);
	IRC_COMMAND(FILTER);
	IRC_COMMAND(DCC);
};

	#undef IRC_COMMAND
#endif
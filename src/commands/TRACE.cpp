#include"commands.hpp"
#include"networking.hpp"

namespace commands {
void TRACE(User& user, std::list<std::string> arguments) {
	(void)arguments;
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_TRACEUSER,
			user.nickname,
			"User connection from " + user.hostname
		},
		server.getName()
	);
	if (user.isServerOperator())
	{
		networking::sendMessage(
			user.getFd(),
			{
				networking::RPL_TRACEOPERATOR,
				user.nickname,
				"Operator connection from " + user.hostname
			},
			server.getName()
		);
	}
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_TRACESERVER, 
			user.nickname,
			"Local server ft_irc"
		},
		server.getName()
	);
	networking::sendMessage(
		user.getFd(),
		{
			std::to_string(262),
			user.nickname,
			"End of trace"
		},
		server.getName()
	);
}
}

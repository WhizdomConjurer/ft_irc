#include"commands.hpp"
#include"networking.hpp"

namespace commands {
void ADMIN(User& user, std::list<std::string> arguments) {
	(void)arguments;
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ADMINME,
			user.nickname,
			"ft_irc with bonus"
		},
		server.getName()
	);
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ADMINLOC1,
			user.nickname,
			"Server location: Heilbronn"
		},
		server.getName()
	);
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ADMINLOC2,
			user.nickname,
			"Hosted by thudinh, reriebsc, ghodges"
		},
		server.getName()
	);
	networking::sendMessage(
		user.getFd(),
		{
			networking::RPL_ADMINEMAIL, 
			user.nickname,
			"Email: abc@xyz.com"
		},
		server.getName()
	);
}
}

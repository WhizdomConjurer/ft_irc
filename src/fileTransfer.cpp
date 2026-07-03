#include "User.hpp"
#include "fileTransfer.hpp"
#include "commands.hpp"
#include "Server.hpp"
#include "commands.hpp"
#include "networking.hpp"

extern Server server;

namespace fileTransfer {

void sendFile(User& user, std::string receiver, std::list<std::string> arguments)
{
	User* receivingUser = server.getUserByNickname(receiver);
	if(receivingUser == NULL) {
		networking::sendMessage(user.getFd(),
			{networking::ERR_NOSUCHNICK, user.nickname, receiver});
		return ;
	}
	std::string dcc = arguments.front();
	arguments.pop_front();
	std::string cmd = arguments.front();
	arguments.pop_front();
	if (cmd != "SEND")
		return ;
	commands::sendEcho(receivingUser->getFd());
	return ;
}

int getFile(User* user, std::string filename)
{
	char readBuffer[FILE_BUFFER + 1];
	int clientSocket = socket(AF_INET6, SOCK_STREAM | SOCK_NONBLOCK, IPPROTO_TCP);
	(void)user;
	sockaddr_in serverAddress;
	serverAddress.sin_family = AF_INET6;
	serverAddress.sin_port = htons(8080);
	serverAddress.sin_addr.s_addr = INADDR_ANY;
	connect(clientSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress));

	std::FILE* f1 = std::fopen(filename.c_str(), "wb");
	while (true) {
		recv(clientSocket, readBuffer, sizeof(readBuffer), 0);
		fwrite(readBuffer, sizeof(readBuffer), 1, f1);
	}
    std::fclose(f1);
	close(clientSocket);
}
}

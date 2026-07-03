#include<iostream>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<unistd.h>
#include<poll.h>
#include<signal.h>
#include<fcntl.h>
#include<cstring>
#include<cassert>
#include<list>
#include<vector>

#include"networking.hpp"
#include"commands.hpp"
#include"Server.hpp"
#define IRC_MESSAGE_SIZE 512
#define GENERIC_MTU 1472

std::list<std::string> outputFilter;

static void logTraffic(int color, int clientSocket, std::string string) {
	std::cout << "\r" << std::flush;
	std::string output = "\e[1;" + std::to_string(color) + "m[" + std::to_string(clientSocket);
	User* user = server.getUserByFd(clientSocket);
	if(user != NULL)
		output += "/" + user -> nickname;
	output += "] " + string + "\e[0;0m";
	std::list<std::string>::iterator filterIterator = outputFilter.begin();
	while(filterIterator != outputFilter.end()) {
		if(filterIterator -> at(0) == '+') {
			if(string.find(filterIterator -> substr(1, std::string::npos)) == std::string::npos)
				return;
		} else if(filterIterator -> at(0) == '-') {
			if(string.find(filterIterator -> substr(1, std::string::npos)) != std::string::npos)
				return;
		}
		filterIterator++;
	}
	std::cout << output << std::endl;
}

namespace networking {
	static std::vector<struct pollfd> polls;
	static std::vector<std::string> buffers;
	static std::vector<std::string> addresses;
	static std::map<int, std::string> sendingQueue;

	bool disconnectClient(int clientSocket) {
		assert(clientSocket != STDIN_FILENO); // Disconnecting stdin doesn't make sense
		std::vector<struct pollfd>::iterator currentPoll = polls.begin() + 2;
		while(currentPoll != polls.end()) {
			if(currentPoll -> fd == clientSocket) {
				logTraffic(34, clientSocket, "-> has disconnected");
				std::map<int, std::string>::iterator queueIterator = sendingQueue.find(clientSocket);
				assert(queueIterator != sendingQueue.end());
				sendingQueue.erase(queueIterator);
				close(clientSocket);
				currentPoll -> fd = -1;
				return true;
			}
			currentPoll++;
		}
		return false;
	}

	ssize_t sendMessage(int clientSocket, const std::list<std::string>& arguments, std::string prefix) {
		if (clientSocket < 0)
			return 0;
		assert(clientSocket >= 0); // The client socket mustn't be invalid
		std::string message;
		std::list<std::string>::const_iterator currentArgument = arguments.begin();
		std::list<std::string>::const_iterator nextArgument;
		while(true) {
			assert(currentArgument -> find("\r\n") == std::string::npos); // Arguments mustn't contain CRLF
			nextArgument = currentArgument;
			nextArgument++;
			if(currentArgument -> find(" ") != std::string::npos) {
				assert(nextArgument == arguments.end()); // Arguments with spaces must be the last
				message.append(":");
			}
			message.append(*currentArgument);
			currentArgument = nextArgument;
			if(currentArgument == arguments.end())
				break;
			message.append(" ");
		}
		if(prefix != "\r\n") {
			assert(prefix.find("\r\n") == std::string::npos); // Prefixes mustn't contain CRLF
			assert(prefix.find(" ") == std::string::npos); // Prefixes mustn't contain spaces
			message.insert(0, " ");
			message.insert(0, prefix);
			message.insert(0, ":");
		}
		logTraffic(31, clientSocket, "<- " + message);
		if(message.length() > 510)
			message.resize(510);
		message.append("\r\n");
		if(clientSocket == 0)
			return message.length();
		#ifdef UNPOLLED_SEND
			send(clientSocket, message.c_str(), message.length(), 0);
		#else
			std::map<int, std::string>::iterator queueIterator = sendingQueue.find(clientSocket);
			assert(queueIterator != sendingQueue.end());
			queueIterator -> second.append(message);
		#endif
		return message.length();
	}
};

static void processBuffer(std::string& buffer, std::string address, std::string separator, int clientSocket) {
	while(true) {
		size_t extractionIndex = buffer.find(separator);
		if(extractionIndex == 0) {
			buffer.erase(0, separator.length());
			continue;
		} else if(extractionIndex == std::string::npos) {
			return;
		}
		std::string message = buffer.substr(0, extractionIndex);
		buffer.erase(0, extractionIndex + separator.length());
		if(message.front() == ':') {
			message.erase(0, message.find(' '));
			message.erase(0, message.find_first_not_of(' '));
			if(message.length() == 0)
				continue;
		}
		logTraffic(32, clientSocket, "-> " + message);
		std::list<std::string> argumentList;
		while(!message.empty()) {
			if(message.front() == ':') {
				message.erase(0, 1);
				argumentList.push_back(message);
				break;
			}
			extractionIndex = message.find(' ');
			argumentList.push_back(message.substr(0, extractionIndex));
			message.erase(0, extractionIndex);
			message.erase(0, message.find_first_not_of(' '));
		}
		commands::executeCommand(clientSocket, argumentList, address);
	}
}

// static std::unordered_map<std::string, Channel*> channels;
Server server;

int main(int argc, char** argv) {

	// MARK: Init inputs and configurations
	if(argc != 3) {
		std::cerr <<
			"Invalid parameters, try this instead:\n"
			"./ircserv <port> <password>"
		<< std::endl;
		return 1;
	}
	uint16_t port;
	{
		std::string portString(argv[1]);
		std::string::iterator portIterator = portString.begin();
		while(portIterator != portString.end() && std::isdigit(*portIterator))
			portIterator++;
		if(portString.length() > 5 ||
		(portString.length() == 5 && portString > "65536") ||
		portIterator != portString.end()) {
			std::cerr << "Invalid port" << std::endl;
			return 1;
		}
		port = std::stoi(portString);
	}
	if(port < 1024) {
		std::cerr << "Warning: Port " << port << " is likely reserved" << std::endl;
	}
	server.loadConfig();

	// MARK: Init networking
	server.startTime = std::time(NULL);
	signal(SIGPIPE, SIG_IGN);
	int serverSocket = socket(AF_INET6, SOCK_STREAM | SOCK_NONBLOCK, IPPROTO_TCP);
	if(serverSocket == -1) {
		std::perror("socket() failed");
		return 1;
	}
	{
		int sockTrue = true;
		int sockFalse = false;
		if(setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &sockTrue, sizeof(int)) == -1) {
			close(serverSocket);
			std::perror("setsockopt(SO_REUSEADDR) failed");
			return 1;
		}
		if(setsockopt(serverSocket, IPPROTO_IPV6, IPV6_V6ONLY, &sockFalse, sizeof(int)) == -1) {
			close(serverSocket);
			std::perror("setsockopt(IPV6_V6ONLY) failed");
			return 1;
		}
		if(setsockopt(serverSocket, IPPROTO_IPV6, IPV6_RECVPKTINFO, &sockTrue, sizeof(int)) == -1) {
			close(serverSocket);
			std::perror("setsockopt(IPV6_RECVPKTINFO) failed");
			return 1;
		}
	}
	{
		struct sockaddr_in6 address = {};
		address.sin6_family = AF_INET6;
		address.sin6_port = htons(port);
		address.sin6_addr = in6addr_any;
		socklen_t addressLength = sizeof(struct sockaddr_in6);
		if(bind(serverSocket, reinterpret_cast<struct sockaddr*>(&address), addressLength) == -1) {
			close(serverSocket);
			std::perror("bind() failed");
			return 1;
		}
	}
	if(listen(serverSocket, 3) == -1) {
		close(serverSocket);
		std::perror("listen() failed");
		return 1;
	}
	networking::polls.push_back((struct pollfd) {.fd = STDIN_FILENO, .events = POLLIN | POLLRDHUP, .revents = 0});
	networking::polls.push_back((struct pollfd) {.fd = serverSocket, .events = POLLIN, .revents = 0});
	User* userPtr = new User(STDIN_FILENO, "ft_irc_console_input", "console");
	server.addUser(userPtr);
	server.getUserByFd(STDIN_FILENO) -> hostname = "0.0.0.0";
	while(true) {

		// MARK: Poll inputs
		int result = poll(networking::polls.data(), networking::polls.size(), 1);
		if(result == -1) {
			std::perror("poll() failed");
			break;
		}
		if(result == 0) {
			continue;
		}

		// MARK: Console input
		if(networking::polls.at(0).revents & networking::polls.at(0).events) {
			char readBuffer[IRC_MESSAGE_SIZE + 1];
			std::memset(readBuffer, 0, IRC_MESSAGE_SIZE + 1);
			ssize_t readSize = read(STDIN_FILENO, &readBuffer, 1);
			if(readSize == 0) {
				break;
			} else if(readSize > 0) {
				static std::string consoleBuffer;
				consoleBuffer.append(readBuffer);
				processBuffer(consoleBuffer, "0.0.0.0", "\n", STDIN_FILENO);
			}
		}

		// MARK: New client connection
		if(networking::polls.at(1).revents & networking::polls.at(1).events) {
			struct sockaddr_storage address;
			socklen_t addressLength = sizeof(address);
			int clientSocket = accept(serverSocket, reinterpret_cast<struct sockaddr*>(&address), &addressLength);
			if(clientSocket == -1) {
				std::perror("accept() failed");
				break;
			}
			fcntl(clientSocket, F_SETFL, O_NONBLOCK);
			logTraffic(34, clientSocket, "-> is connecting");
			char addressString[64];
			if(inet_ntop(address.ss_family, &address, addressString, addressLength) == NULL) {
				std::perror("inet_ntop() failed");
				break;
			}
			networking::polls.push_back((struct pollfd) {.fd = clientSocket, .events = POLLIN | POLLOUT | POLLRDHUP, .revents = 0});
			networking::buffers.emplace_back();
			networking::addresses.emplace_back(addressString);
			networking::sendingQueue.insert({clientSocket, ""});
		}
		std::map<std::string, struct pollfd> testMap;
		std::vector<struct pollfd>::iterator currentPoll = networking::polls.begin() + 2;
		std::vector<std::string>::iterator currentBuffer = networking::buffers.begin();
		std::vector<std::string>::iterator currentAddress = networking::addresses.begin();
		while(currentPoll != networking::polls.end() && currentBuffer != networking::buffers.end() && currentAddress != networking::addresses.end()) {
			char receivedBuffer[IRC_MESSAGE_SIZE + 1];
			ssize_t receivedSize = -1;
			std::memset(receivedBuffer, 0, IRC_MESSAGE_SIZE + 1);
			if (currentPoll -> revents & POLLIN)
				receivedSize = recv(currentPoll -> fd, receivedBuffer, IRC_MESSAGE_SIZE, 0);
			// MARK: Buffered send
			// We completely disregard the CRLF here because our buffered sends happen on the byte level
			if (receivedSize != 0 && currentPoll -> revents & POLLOUT) {
				std::map<int, std::string>::iterator queueIterator = networking::sendingQueue.find(currentPoll -> fd);
				assert(queueIterator != networking::sendingQueue.end());
				std::string& queueString = queueIterator -> second;
				size_t sendSize = queueString.length();
				if(sendSize > GENERIC_MTU)
					sendSize = GENERIC_MTU;
				send(currentPoll -> fd, queueString.c_str(), sendSize, 0);
				queueString.erase(0, sendSize);
			}

			// MARK: Client disconnect
			if(receivedSize == 0) {
				User* user = server.getUserByFd(currentPoll -> fd);
				if(user == NULL) {
					logTraffic(34, currentPoll -> fd, "-> has disconnected");
					close(currentPoll -> fd);
					currentPoll = networking::polls.erase(currentPoll);
					currentBuffer = networking::buffers.erase(currentBuffer);
					currentAddress = networking::addresses.erase(currentAddress);
				} else {
					commands::executeCommand(currentPoll  -> fd, {"QUIT", "disconnected improperly"}, *currentAddress);
				}

			// MARK: Client packet
			} else if(receivedSize > 0) {
				currentBuffer -> append(receivedBuffer);
				processBuffer(*currentBuffer, *currentAddress, "\r\n", currentPoll -> fd);
			}
			currentPoll++;
			currentBuffer++;
			currentAddress++;
		}
		assert(currentPoll == networking::polls.end() && currentBuffer == networking::buffers.end() && currentAddress == networking::addresses.end()); // Each socket must have the same amount of polls and buffers
		currentPoll = networking::polls.begin() + 2;
		currentBuffer = networking::buffers.begin();
		currentAddress = networking::addresses.begin();
		while(currentPoll != networking::polls.end() || currentBuffer != networking::buffers.end() || currentAddress != networking::addresses.end()) {
			if(currentPoll -> fd == -1) {
				currentPoll = networking::polls.erase(currentPoll);
				currentBuffer = networking::buffers.erase(currentBuffer);
				currentAddress = networking::addresses.erase(currentAddress);
				continue;
			}
			currentPoll++;
			currentBuffer++;
			currentAddress++;
		}
		assert(currentPoll == networking::polls.end() && currentBuffer == networking::buffers.end() && currentAddress == networking::addresses.end()); // Each socket must have the same amount of polls and buffers
	}

	// MARK: Terminate networking
	std::vector<struct pollfd>::iterator currentPoll = networking::polls.begin() + 2;
	while(currentPoll != networking::polls.end()) {
		User* user = server.getUserByFd(currentPoll -> fd);
		if(user != NULL) { // If this condition fails, there exists a client socket that doesn't have an associated user yet
			networking::sendMessage(currentPoll -> fd, {"ERROR", "Server closed"});
		}
		close(currentPoll -> fd);
		currentPoll++;
	}
	close(serverSocket);
}

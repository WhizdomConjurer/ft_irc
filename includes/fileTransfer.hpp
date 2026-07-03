#ifndef FILETRANSFER_HPP
# define FILETRANSFER_HPP

#include<iostream>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<unistd.h>
#include<cstring>
#include<cassert>
#include<list>
#include<vector>
#include<fstream>
#define FILE_BUFFER 1024

namespace fileTransfer {
	void sendFile(User& user, std::string receiver, std::list<std::string> arguments);
	int getFile(User* sender, std::string filename);
}

#endif
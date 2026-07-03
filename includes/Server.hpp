#pragma once

#include <list>
#include <ctime>
#include <string>
#include <iostream>
#include <unordered_map>

#include "Channel.hpp"
#include "config.hpp"
class User;

class Server {
	private:
		std::string _name;
		std::unordered_map<int, User*> _users;                 // key = fd
		std::unordered_map<std::string, Channel*> _channels;   // key = channel name
		config::list_t* _config;

	public:
		std::time_t startTime;

		Server();
		Server(std::unordered_map<std::string, Channel*> &_channels);
		~Server();

		const std::string& getName() const;
		const std::unordered_map<int, User*>getUsers() const;
		const config::list_t& getConfig();
		std::unordered_map<int, User*> getServerOperators() const;
		std::unordered_map<std::string, Channel*>& getChannels();

		void loadConfig();

		void addUser(User *user);
		void removeUser(User *user);
		void addChannel(std::string newChannel);
		void removeChannel(std::string channel);
		void changeChannelName(Channel &channel, std::string newName);
		void changeChannelTopic(Channel &channel, std::string newTopic);

		User *getUserByFd(int fd);
		User *getUserByNickname(const std::string _nickname);
		Channel *getChannelByName(const std::string cName);
		bool isUserOnChannel(const User* user, const Channel* channel);
		void inviteUser(User &user, std::string channelName);
		void broadcast(std::string channelName, User &user,
				const std::list<std::string>& argumentList, std::string prefix);
};

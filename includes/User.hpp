#pragma once

#include <iostream>
#include <string>
#include <list>
#include <map>
#include <set>
#include <unordered_set>

class Channel;

enum status {
	ONLINE,
	IDLE,
	OFFLINE
};

class User{
	private:
		int _fd;
		std::unordered_set<Channel*> _joinedChannels;
		bool _isServerOperator = false;
		status _status = ONLINE;
		std::set<char> _mode;

	public:
		std::string username;
		std::string nickname;
		std::string realname;
		std::string hostname = "127.0.0.1";
		std::string awayMessage = "";

		User();
		User(int fd, std::string username, std::string nickname);
		User &operator=(const User &other); 
		User(const User &other);
		~User();

		const std::string &getCurrentChannel() const;
		const std::unordered_set<Channel*> &getChannels() const;
		const int &getFd() const;
		void setFd(int fd);
		void detach(); // Fuzzy workaround to facilitate WHOWAS
		enum status getStatus() const;
		void setStatus(enum status newStatus);
		bool isServerOperator() const ;
		void setOperatorStatus(bool operatorStatus);
		void addMode(char m);
		void removeMode(char m);
		std::set<char> getMode() const ;
		bool hasMode(char m);
		bool isAway() const ;
		void joinChannel(Channel &channel);
		void leaveChannel(Channel &channel);
};

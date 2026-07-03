#pragma once

#include <set>
#include <list>
#include <string>
#include <iostream>
#include <unordered_set>

class User;

class Channel {
	private:
		std::string _name;
		std::string _topic;
		std::string _key = "";
		unsigned int _userLimit = 200;

		std::unordered_set<User*> _members;
		std::unordered_set<User*> _operators;
		std::unordered_set<User*> _banned;
		std::unordered_set<User*> _kicked;
		
		std::set<char> _mode;

	public:
		Channel();
		Channel(std::string Channelname, std::string _topic);
		~Channel();
		
		const std::string& getName() const;
		const std::string& getTopic() const;
		const std::string getMode() const;
		const std::string& getKey() const;
		unsigned int getUserLimit() const;

		const std::unordered_set<User*> getMembers() const;
		const std::unordered_set<User*> getOperators() const;
		const std::unordered_set<User*> getBannedList() const;
		const std::unordered_set<User*> getKickedList() const;

		void setName(std::string name);
		void setTopic(std::string topic);
		void setKey(std::string newKey);
		void setUserLimit(unsigned int newLimit);

		void addUser(User &user);
		void removeUser(User &user);
		void addToBannedList(User &user);
		void addToKickedList(User &user);
		void addOperator(User &user);
		void removeOperator(User &user);

		void broadcast(std::string msg);
		bool isChannelOperator(const User *user) const;
		
		void addMode(char mode);
		void removeMode(char mode);
		bool isInviteOnly() const;
		bool hasKey() const;
		bool isTopicRestricted() const;
};

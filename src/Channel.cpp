#include "Channel.hpp"
#include "User.hpp"
#include "utils.hpp"
#include <set>

Channel::Channel() : _name("Default Channel"), _topic("Default _topic")
{
	_mode.insert('n');
	_mode.insert('t');
}

Channel::Channel(std::string channelName, std::string topic)
	: _name(channelName), _topic(topic) 
{
	_mode.insert('n');
	_mode.insert('t');
}

Channel::~Channel(){}

void Channel::addUser(User &user) {
	// for (User* u : _members)
	// 	if (u ->username == user.username)
	// 		return ;
	_members.insert(&user);
}

void Channel::removeUser(User &user) {
	removeOperator(user);
	_members.erase(&user);
	return;
}

void Channel::broadcast(std::string msg) {
	(void)msg;
}

void Channel::setTopic(std::string topic) {
	_topic = topic;
}

const std::string& Channel::getName() const
{
	return _name;
}

const std::string& Channel::getTopic() const
{
	return _topic;
}

const std::string Channel::getMode() const
{
	std::string modeString = "+";
	for (std::set<char>::iterator it=_mode.begin(); it != _mode.end(); ++it)
		modeString.append(std::string(1, *it));
	return modeString;
}
const std::string& Channel::getKey() const
{
	return _key;
}

unsigned int Channel::getUserLimit() const
{
	return _userLimit;
}

const std::unordered_set<User*> Channel::getMembers() const
{
	return _members;
}

const std::unordered_set<User*> Channel::getOperators() const
{
	return _operators;
}

const std::unordered_set<User*> Channel::getBannedList() const
{
	return _banned;
}

const std::unordered_set<User*> Channel::getKickedList() const
{
	return _kicked;
}

void Channel::addToBannedList(User &user)
{
	_banned.insert(&user);
}

void Channel::addToKickedList(User &user)
{
	_kicked.insert(&user);
}

bool Channel::isChannelOperator(const User *user) const
{
    for (User *u : _operators) {
        if (u -> username == user -> username)
            return true;
    }
    return false;
	// return _operators.count(const_cast<User*>(user));
}

void Channel::addOperator(User &user)
{
	_operators.insert(&user);
}

void Channel::removeOperator(User &user)
{
	_operators.erase(&user);
}

void Channel::setName(std::string name) 
{
	_name = name;
}

void Channel::setKey(std::string newKey)
{
	_key = newKey;
}

void Channel::setUserLimit(unsigned int newLimit)
{
	// check new value
	_userLimit = newLimit;
}

void Channel::addMode(char mode)
{
	_mode.insert(mode);
}

void Channel::removeMode(char mode)
{
	_mode.erase(mode);
}

bool Channel::isInviteOnly() const
{
	std::set<char>::iterator it = _mode.find('i');
	if (it != _mode.end())
		return true;
	return false;
}

bool Channel::hasKey() const
{
	std::set<char>::iterator it = _mode.find('k');
	if (it != _mode.end())
		return true;
	return false;
}

bool Channel::isTopicRestricted() const
{
	std::set<char>::iterator it = _mode.find('t');
	if (it != _mode.end())
		return true;
	return false;
}
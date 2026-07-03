#include "User.hpp"
#include "Channel.hpp"

User::User(){}

User::User(int fd, std::string username, std::string nickname)
	:  _fd(fd), username(username), nickname(nickname)
{}

User::User(const User &other)
{
	_fd = other._fd;
	username = other.username;
	nickname = other.nickname;
	realname = other.realname;
	hostname = other.hostname;
	awayMessage = other.awayMessage;
	_joinedChannels = other._joinedChannels;
	_isServerOperator = other._isServerOperator;
	_status = other._status;
	_mode = other._mode;
}

User &User::operator=(const User &other)
{
	if (this != &other) {
		_fd = other._fd;
		username = other.username;
		nickname = other.nickname;
		realname = other.realname;
		hostname = other.hostname;
		awayMessage = other.awayMessage;
		_joinedChannels = other._joinedChannels;
		_isServerOperator = other._isServerOperator;
		_status = other._status;
		_mode = other._mode;
	}
	return *this;
}

User::~User(){}

const int &User::getFd() const
{
	return _fd;
}

void User::setFd(int fd)
{
	_fd = fd;
}

const std::unordered_set<Channel*> &User::getChannels() const
{
	return _joinedChannels;
}

bool User::isServerOperator() const
{
	return _isServerOperator || _fd == 0;
}

void User::setOperatorStatus(bool operatorStatus)
{
	_isServerOperator = operatorStatus;
}

bool User::isAway() const
{
	if (awayMessage.empty())
		return false;
	return true;
}

void User::detach() {
	_fd = -1;
}

enum status User::getStatus() const
{
	return _status;
}

void User::setStatus(enum status newStatus)
{
	_status = newStatus;
}

void User::addMode(char m)
{
	_mode.insert(m);
}

void User::removeMode(char m)
{
	_mode.erase(m);
}

void User::joinChannel(Channel &channel)
{
	channel.addUser(*this);
	_joinedChannels.insert(&channel);
}

void User::leaveChannel(Channel &channel)
{
	channel.removeUser(*this);
	_joinedChannels.erase(&channel);
}

std::set<char> User::getMode() const
{
	return _mode;
}

bool User::hasMode(char m)
{
	std::set<char> userMode = getMode();
	std::set<char>::const_iterator search = userMode.find(m);
	if (search != userMode.end())
		return true;
	return false;
}

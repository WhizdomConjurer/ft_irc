#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include "networking.hpp"
#include<fstream>
#include<sstream>
#include<cassert>

Server::Server() {
	_name = "discolight";
}

Server::Server(std::unordered_map<std::string, Channel*> &channels) : _name("discolight"), _channels(channels)
{}

Server::~Server() {
	config::deleteList(_config);
	for (auto& [fd, user] : _users)
        delete user;
	for (auto& [name, channel] : _channels)
        delete channel;
}

const std::string& Server::getName() const
{
	return _name;
}

const std::unordered_map<int, User*> Server::getUsers() const
{
	return _users;
}

std::unordered_map<int, User*> Server::getServerOperators() const
{
	std::unordered_map<int, User*> operators;
	const std::unordered_map<int, User*>& users = getUsers();

	for (std::unordered_map<int, User*>::const_iterator it=users.begin(); it!=users.end(); ++it)
	{
		User* user = it -> second;
		if (user && user->isServerOperator())
			operators.insert({user -> getFd(), user});
	}
	return operators;
}

const config::list_t& Server::getConfig() {
	return *_config;
}

std::unordered_map<std::string, Channel*>& Server::getChannels()
{
	return _channels;
}

void Server::loadConfig() {
	config::deleteList(_config);
	std::fstream configFile("config.txt");
	if(configFile.fail()) {
		_config = new config::list_t;
		return;
	}
	std::stringstream configBuffer;
	configBuffer << configFile.rdbuf();
	std::string configString = configBuffer.str();
	if(!config::analyzeAndTokenize(configString)) {
		_config = new config::list_t;
		return;
	}
	_config = config::parse(configString);
	std::cout << "[Successfully loaded config]\n" << std::endl;
	config::printList(_config, 0);
}

void Server::addUser(User *user)
{
	_users.insert({user->getFd(), user});
}

void Server::removeUser(User* user)
{
    if (!user) return;
    // Remove user from all channels
    for (auto& [name, channelPtr] : _channels) {
        if (channelPtr)
            channelPtr->removeUser(*user);
    }
    _users.erase(user->getFd());
}

void Server::addChannel(std::string name)
{
	Channel* ch = new Channel(name, "Default topic");
    _channels[name] = ch;
}

void Server::removeChannel(std::string channel) {
	std::unordered_map<std::string, Channel*>::iterator it =_channels.find(channel);
	if (it != _channels.end()) {
		Channel *chPtr = it -> second;
		delete (chPtr);
		_channels.erase(channel);
	}
}

void Server::changeChannelName(Channel &channel, std::string newName)
{
	channel.setName(newName);
}

void Server::changeChannelTopic(Channel &channel, std::string newTopic)
{
	channel.setTopic(newTopic);
}

void Server::inviteUser(User &user, std::string channelName)
{
	std::unordered_map<std::string, Channel*>::iterator chit = _channels.find(channelName);
	chit->second -> addUser(user);
}

User *Server::getUserByFd(int fd)
{
	auto it = _users.find(fd);
    if (it != _users.end())
        return it->second;
    return nullptr;
}

User *Server::getUserByNickname(const std::string _nickname)
{
	std::unordered_map<int, User*>::iterator it;
	for (it =_users.begin(); it != _users.end(); ++it)
	{
		if (it-> second -> nickname == _nickname)
			return (&(*it -> second));
	}
	return NULL;
}

Channel *Server::getChannelByName(const std::string cName)
{
	/*try {
		return &_channels.at(cName);
		throw 1;
	}
	catch (int errorCode) {
		return NULL;
	}*/
	std::unordered_map<std::string, Channel*>::iterator channelIterator = _channels.find(cName);
	if(channelIterator == _channels.end())
		return NULL;
	else
		return channelIterator -> second;
}

bool Server::isUserOnChannel(const User* user, const Channel* channel)
{
    if (!user || !channel)
        return false;

    const std::unordered_set<User*> members = channel->getMembers();
    for (User* u : members) {
        if (u -> username == user->username)
            return true;
    }
    return false;
}

void Server::broadcast(std::string channelName, User &user,
		const std::list<std::string>& argumentList, std::string prefix)
{
	Channel *ch = getChannelByName(channelName);
	if (ch == nullptr)
	{
		networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, channelName }
        );
        return;
	}
	std::unordered_set<User*> userSet = ch->getMembers();
	std::cout << userSet.size() << std::endl;
	for(User* u : userSet)
	{
		networking::sendMessage(
			u->getFd(),
			argumentList,
			prefix
		);
	}
}

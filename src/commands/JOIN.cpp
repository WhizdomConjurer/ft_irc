/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   JOIN.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/17 12:53:16 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/08 14:42:33 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include"commands.hpp"
#include"networking.hpp"
#include"Server.hpp"
#include<cassert>

void commands::JOIN(User& user, std::list<std::string> arguments) {
	std::string channelName = arguments.front();
	arguments.pop_front();
	if(!checkChannelNameValidity(channelName, user))
		return;
	std::unordered_map<std::string, Channel*>& channels = server.getChannels();
	std::unordered_map<std::string, Channel*>::iterator channelIterator = channels.begin();
	
	if(channels.find(channelName) == channels.end()) {
		server.addChannel(channelName);
		channelIterator = server.getChannels().find(channelName);
		channelIterator -> second -> addOperator(user);
	}
	assert(channelIterator != channels.end());
	Channel* channel = channelIterator -> second;
	const std::string* limitString = config::getValueById(&server.getConfig(), "channel_limit");
	int channelLimit = 10;
	if(limitString != NULL) {
		channelLimit = std::atoi(limitString -> c_str());
		if(channelLimit < 0)
			channelLimit = 10;
	}
	if(user.getChannels().size() > static_cast<size_t>(channelLimit)) {
		networking::sendMessage(user.getFd(), {networking::ERR_TOOMANYCHANNELS});
	}
	const std::unordered_set<User*>& bannedList = channel -> getBannedList();
	std::unordered_set<User*>::const_iterator bannedIterator = bannedList.begin();
	while(bannedIterator != bannedList.end()) {
		User* u = *bannedIterator;
		if(u -> nickname == user.nickname)
			break;
		bannedIterator++;
	}
	if(bannedIterator != bannedList.end()) {
		networking::sendMessage(user.getFd(), {networking::ERR_BANNEDFROMCHAN, user.nickname, "You are banned from this channel"});
		return;
	}
	if(channel -> getUserLimit() <= channel -> getMembers().size()) {
		networking::sendMessage(user.getFd(), {networking::ERR_CHANNELISFULL, user.nickname, "This channel is full"});
		return;
	}
	if(channel -> getMode().find("i") != std::string::npos) {
		networking::sendMessage(user.getFd(), {networking::ERR_INVITEONLYCHAN, user.nickname, "This channel is invite-only"});
		return;
	}
	if(channel -> getMode().find("k") != std::string::npos) {
		if(arguments.empty()) {
			networking::sendMessage(user.getFd(), {networking::ERR_BADCHANNELKEY, user.nickname, "Channel key required"});
			return;
		}
		std::string providedKey = arguments.front();
		arguments.pop_front();
		if(providedKey != channel -> getKey()) {
			networking::sendMessage(user.getFd(), {networking::ERR_BADCHANNELKEY, user.nickname, "Incorrect channel key"});
			return;
		}
	}
   	if (server.isUserOnChannel(&user, channel))
        return;
	user.joinChannel(*channel);
	std::unordered_set<User*> members = channel -> getMembers();
	for (User* u : members) {
		commands::sendEcho(u -> getFd());
		// memberIterator++;
	}
	std::string channelTopic = channel -> getTopic();
	networking::sendMessage(user.getFd(), {networking::RPL_TOPIC, user.nickname, channelName, channelTopic});
	std::cout << "JOIN number channels: " << server.getChannels().size() << std::endl;
}

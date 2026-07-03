/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   KICK.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 10:27:39 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/08 14:24:22 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"

bool     isValidChannelName(std::string name);

namespace commands {

void KICK(User &user, std::list<std::string> arguments)
{
    // Syntax: KICK <channel> <user> [<comment>]
    const std::string channelName = arguments.front();
    arguments.pop_front();
    const std::string targetNick = arguments.front();
    arguments.pop_front();

    // Optionaler Kick-Grund
    std::string comment = "Kicked by operator";
    if (!arguments.empty())
    {
        const std::string rest = arguments.front();
        if (!rest.empty() && rest[0] == ':')
            comment = rest.substr(1);
        else
            comment = rest;
    }
    if (!isValidChannelName(channelName))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, channelName }
        );
        return;
    }

    Channel* ch = server.getChannelByName(channelName);
    if (ch == NULL)
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, channelName }
        );
        return;
    }

    if (!server.isUserOnChannel(&user, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOTONCHANNEL, channelName }
        );
        return;
    }

    User* target = server.getUserByNickname(targetNick);
    if (target == NULL)
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHNICK, targetNick }
        );
        return;
    }

    if (!server.isUserOnChannel(target, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_USERNOTINCHANNEL, targetNick, channelName }
        );
        return;
    }

    if (!ch->isChannelOperator(&user))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_CHANOPRIVSNEEDED, channelName }
        );
        return;
    }

    // --- Erfolg ---
    // Broadcast an alle Channel-Mitglieder inkl. gekicktem User
    const std::unordered_set<User*>& members = ch->getMembers();
    for (User* u : members)
    {
        networking::sendMessage(
            u->getFd(),
            { "KICK", channelName, targetNick, ":" + comment },
            user.nickname // Prefix z. B. ":Whiz!user@host"
        );
    }

    // --- Direkte Benachrichtigung an den Gekickten ---
    networking::sendMessage(
        target->getFd(),
        { "NOTICE", std::string("You have been kicked from ") + channelName + " (" + comment + ")" }
    );

    // --- Channel-State updaten ---
    target->leaveChannel(*ch);
    ch->addToKickedList(*target);
	if (ch -> getMembers().size() == 0 && ch -> getOperators().size() == 0)
		server.removeChannel(channelName);
    // Debug-Log für Server
    std::cout << "[DEBUG] " << user.nickname
              << " kicked " << targetNick
              << " from " << channelName
              << " with message: \"" << comment << "\"" << std::endl;
}

} // namespace commands

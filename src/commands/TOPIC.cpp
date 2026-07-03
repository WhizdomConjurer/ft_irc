/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   TOPIC.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 11:04:07 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/10 14:18:15 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include "utils.hpp"

// Nur Ops dürfen Topic setzen +t
static bool canSetTopic(const User& user, const Channel* channel)
{
	const std::string chModes = channel->getMode();
    if (chModes.find("t") == std::string::npos)
        return true;

    // Channel-Operator oder globaler Operator erforderlich
    if (channel->isChannelOperator(&user))
		return true;
    return user.isServerOperator();
}

namespace commands {

// * TOPIC - Change or view the channel topic
//   Syntax:
//     TOPIC <channel>            → zeigt Topic oder 331 RPL_NOTOPIC
//     TOPIC <channel> :<topic>   → setzt Topic (oder leert, wenn leer)
void TOPIC(User& user, std::list<std::string> arguments)
{
    const std::string channelName = arguments.front();
    arguments.pop_front();

    // Channelname validieren & Channel holen
    if (!isValidChannelName(channelName))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, user.nickname, channelName }
        );
        return;
    }

    Channel* ch = server.getChannelByName(channelName);
    if (ch == NULL)
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, user.nickname, channelName }
        );
        return;
    }

    // User muss auf dem Channel sein (RFC: mindestens fürs Setzen; viele Server verlangen es auch fürs Lesen)
    if (!server.isUserOnChannel(&user, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOTONCHANNEL, user.nickname, channelName }
        );
        return;
    }

    // FALL A: Nur anzeigen, kein Topic-Parameter übergeben
    if (arguments.empty())
    {
        const std::string current = ch->getTopic();
        if (current.empty())
        {
            networking::sendMessage(
                user.getFd(),
				{ networking::RPL_NOTOPIC, user.nickname, channelName }
            );
        }
        else
        {
            networking::sendMessage(
                user.getFd(),
				{ networking::RPL_TOPIC, user.nickname, channelName, current }
            );
        }
        return;
    }
    // FALL B: Topic setzen/ändern (trailing Param erlaubt leeren String zum Löschen)
    std::string newTopic;
    {
        const std::string rest = arguments.front();
        if (!rest.empty() && rest[0] == ':')
            newTopic = rest.substr(1);  // trailing
        else
            newTopic = rest;            // einwort-topic (selten genutzt)
    }
    // Berechtigungen prüfen
    if (!canSetTopic(user, ch))
    {
        networking::sendMessage(
            user.getFd(),
			{ networking::ERR_CHANOPRIVSNEEDED, user.nickname, channelName, "You're not channel operator" }
        );
        return;
    }
    ch->setTopic(newTopic);
    // Broadcast an alle Channel-Mitglieder: :<nick> TOPIC <channel> :<topic>
	std::list<std::string> argumentList = { "TOPIC", channelName, newTopic };
	server.broadcast(channelName, user, argumentList, user.nickname);

    // Optional: Wenn du direkt dem Setzer noch den finalen Zustand spiegeln willst:
    if (newTopic.empty())
    {
        networking::sendMessage(
            user.getFd(),
			{ networking::RPL_NOTOPIC, user.nickname, channelName }
        );
    }
    else
    {
        networking::sendMessage(
            user.getFd(),
            { networking::RPL_TOPIC, user.nickname, channelName, newTopic }
        );
    }
}

} // namespace commands

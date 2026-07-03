/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   INVITE.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 10:08:06 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/10 14:41:19 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"
#include "Server.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include "utils.hpp"

// Prüft, ob der Einladende die Berechtigung hat, jemanden einzuladen
bool userHasInvitePrivilege(const User& user, const Channel* channel)
{
    // 1. Wenn der Channel keinen speziellen Modus hat (kein INVITEONLY), darf jeder einladen
    if (channel->isInviteOnly())
        return true;

    // 2. Wenn der User in der Operatorliste des Channels steht → darf einladen
    if (channel->isChannelOperator(&user))
		return true;
	if (user.isServerOperator())
		return  true;
    // Sonst keine Berechtigung
    return false;
}

namespace commands {

void INVITE(User& user, std::list<std::string> arguments)
{
    const std::string targetNick = arguments.front();
    arguments.pop_front();
    const std::string channelName = arguments.front();
	arguments.pop_front();

    if (!isValidChannelName(channelName))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHCHANNEL, user.nickname, channelName }
        );
        return;
    }

    User* target = server.getUserByNickname(targetNick);
    if (target == NULL)
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOSUCHNICK, user.nickname, targetNick }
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
    // Einladender muss auf dem Channel sein
    if (!server.isUserOnChannel(&user, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_NOTONCHANNEL, user.nickname, channelName }
        );
        return;
    }
    // Prüfen, ob Ziel-User schon Mitglied ist
    if (server.isUserOnChannel(target, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_USERONCHANNEL, user.nickname, targetNick, channelName }
        );
        return;
    }
    // Rechte prüfen (z. B. ChanOp oder +i – abhängig von deiner Mode-Logik)
    if (!userHasInvitePrivilege(user, ch))
    {
        networking::sendMessage(
            user.getFd(),
            { networking::ERR_CHANOPRIVSNEEDED, user.nickname, channelName }
        );
        return;
    }
	if (target->isAway())
	{
		networking::sendMessage(
			user.getFd(),
			{ networking::RPL_AWAY, user.nickname, targetNick, channelName }
		);
		return ;
	}
    // Erfolg: RPL_INVITING (341) an den Einladenden
    networking::sendMessage(
        user.getFd(),
        { networking::RPL_INVITING, user.nickname, targetNick, channelName }
    );
	server.inviteUser(*target, ch->getName());
    // INVITE-Nachricht an den Ziel-User
    // RFC-Form: :<userNick> INVITE <targetNick> :<channel>
    // -> Prefix via 3. Parameter; Channel als Trailing-Param mit ':'
    networking::sendMessage(
        target->getFd(),
        { "INVITE", targetNick, ":" + channelName },
        user.nickname // Prefix
    );
    // (Optional) 12) Wenn Ziel-User "away" ist, kannst du RPL_AWAY (301) an den Einladenden senden.
    // Das setzt aber voraus, dass du irgendwo Away-Status führst.
}

}

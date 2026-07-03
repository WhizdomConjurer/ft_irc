/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   MODE.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 11:13:39 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/08 14:48:50 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"
#include "Channel.hpp"
#include "User.hpp"
#include "utils.hpp"

// Policy: Wer darf MODE setzen?
static bool canChangeChannelMode(User *who, const Channel ch)
{
    // Globaler Operator darf immer
    if (who -> isServerOperator()) return true;
    // Channel-Operator darf auch
    if (ch.isChannelOperator(who)) return true;
    return false;
}

// static bool isValidModeChar(char c)
// {
// 	const std::string validModes = "itkolmsnp";
// 	return (validModes.find(c) != std::string::npos);
// }

namespace commands {

// MODE <channel>                   -> zeigt aktuellen Mode (324)
// MODE <channel> +i / -i           -> setzt/entfernt invite-only (symbolisch)
// MODE <channel> +t / -t           -> setzt/entfernt topic-Op-only (symbolisch)
// MODE <channel> +k <key> / -k     -> (PLACEHOLDER) -> Unknown Mode (ohne Channel-Storage)
// MODE <channel> +l <n> / -l       -> (PLACEHOLDER) -> Unknown Mode (ohne Channel-Storage)
// MODE <channel> +o <nick> / -o    -> (PLACEHOLDER) -> Unknown Mode (ohne ChanOp-Setter)
void MODE(User &user, std::list<std::string> arguments)
{
    const std::string mask = arguments.front();
    arguments.pop_front();
	std::cout << mask << std::endl;
	if (mask.find("#") != std::string::npos)
	{
		mask.substr(1, mask.length());
		Channel* ch = server.getChannelByName(mask);
		if (!ch)
		{
			networking::sendMessage(
				user.getFd(),
				{ networking::ERR_NOSUCHCHANNEL, user.nickname, mask });
			return;
		}
		std::string channelName = mask;
		// Optional: Viele IRCds verlangen Membership, um Channel-Mode zu sehen/ändern
		if (!server.isUserOnChannel(&user, ch))
		{
			networking::sendMessage(
				user.getFd(),
				{ networking::ERR_NOTONCHANNEL,	user.nickname, channelName }
			);
			return;
		}

		// MARK: Ohne weitere Args: aktuellen Mode anzeigen
		if (arguments.empty())
		{
			std::string flags = ch->getMode();
			// RFC: 324 RPL_CHANNELMODEIS <channel> <modestring> [mode args]
			networking::sendMessage(
				user.getFd(),
				{ networking::RPL_CHANNELMODEIS, user.nickname,	channelName,
				flags.empty() ? "+" : flags }
			);
			return;
		}

		// MARK: Mit Args: Mode-String parsen
		std::string modes = arguments.front();
		// for (char mode : modes) {
		// 	if (isValidModeChar(mode) == false) {
		// 		networking::sendMessage(
		// 			user.getFd(),
		// 			{ networking::ERR_UMODEUNKNOWNFLAG, user.nickname, std::string(1, mode), "is unknown mode char" }
		// 		);
		// 		return;
		// 	}
		// }
			
		arguments.pop_front();
		// Berechtigung prüfen (nur für Änderungen)
		if (!canChangeChannelMode(&user, *ch))
		{
			networking::sendMessage(
				user.getFd(),
				{ networking::ERR_CHANOPRIVSNEEDED, user.nickname, channelName }
			);
			return;
		}
		// MARK: Parser: + / - Status
		bool adding = true;
		for (size_t i = 0; i < modes.size(); ++i)
		{
			std::cout << "mode char: " << modes[i] << std::endl;
			char c = modes[i];
			if (c == '+') { adding = true;  continue; }
			if (c == '-') { adding = false; continue; }
			switch (c)
			{
				// --- i: invite-only ---
				case 'i':
				{
					if (adding)
						ch->addMode(c);
					else
						ch->removeMode(c);
					break;
				}
				// --- t: Topic nur durch ChanOps ---
				case 't':
				{
					if (adding)
						ch->addMode(c);
					else
						ch->removeMode(c);
					break;
				}
				// --- k: key setzen/entfernen
				case 'k':
				{
					// +k braucht 1 Argument (key), -k keines
					if (adding) {
						if (arguments.empty())
						{
							networking::sendMessage(
								user.getFd(),
								{ networking::ERR_KEYSET, channelName }
							);
							return;
						}
						std::string key = arguments.front();
						arguments.pop_front();
						if (key.empty() || key.find(',') != std::string::npos || key.find(' ') != std::string::npos)
						{
							networking::sendMessage(
								user.getFd(),
								{ networking::ERR_KEYSET, channelName }
							);
							return;
						}
						ch->setKey(key);
						ch->addMode(c);
					}
					else
					{
						if (ch->getKey().empty() || arguments.empty() || arguments.front() != ch->getKey())
						{
							networking::sendMessage(
								user.getFd(),
								{ networking::ERR_KEYSET, channelName },
								server.getName()
							);
							return;
						}
						ch->setKey("");
						ch->removeMode(c);
					}
					break;
				}
				// --- o: chanop vergeben/entziehen
				case 'o':
				{
					// +o/-o braucht 1 Argument (nickname)
					if (arguments.empty())
						return (sendNeedMoreParams(user, "MODE"));

					std::string opName = arguments.front();
					arguments.pop_front();
					User *op = server.getUserByNickname(opName);
					if (!op) {
						networking::sendMessage(
							user.getFd(),
							{
								networking::ERR_NOSUCHNICK,
								user.nickname, opName,
								"No such nick/channel"
							},
							server.getName()
						);
						return;
					}
					if (adding)
					{
						op->addMode('o');
						ch->addOperator(*op);
					}
					else {
						op->removeMode('o');
						ch->removeOperator(*op);
					}
					break;
				}

				// --- l: limit setzen/entfernen
				case 'l':
				{
					// +l braucht <n>, -l keins
					if (adding)
					{
						if (arguments.empty())
							return (sendNeedMoreParams(user, "MODE"));
						std::string limit = arguments.front();
						arguments.pop_front();
						unsigned int lim = static_cast<unsigned int>(stoi(limit));
						if (lim != 0)
						{
							ch->setUserLimit(std::stoi(limit));
							ch->addMode(c);
						}
					}
					else
					{
						ch->setUserLimit(200);
						ch->removeMode(c);
					}
					break;
				}
				default:
				{
					networking::sendMessage(
						user.getFd(),
						{ networking::ERR_UMODEUNKNOWNFLAG, user.nickname, std::string(1, c), "is unknown mode char" }
					);
					modes.erase(i, 1);
					--i;
				}
			}
		}
		server.broadcast(channelName, user, { "MODE", channelName, modes }, user.nickname);
	}
	else
	{
		User* target = server.getUserByNickname(mask);
		if (!target)
		{
			networking::sendMessage(
				user.getFd(),
				{ networking::ERR_NOSUCHNICK, user.nickname, mask, "No such nick/channel" });
			return;
		}
		if (arguments.empty())
		{
			sendNeedMoreParams(user, "MODE");
			return ;
		}
		std::string modes = arguments.front();
		arguments.pop_front();
		bool adding;
		for (size_t i = 0; i < modes.size(); ++i)
		{
			char c = modes[i];
			if (c == '+') { adding = true;  continue; }
			if (c == '-') { adding = false; continue; }
			// std::cout << "c is:" << c << std::endl;
			switch (c)
			{
				// --- i: invite-only ---
				case 'i':
				{
					if (adding)
						target->addMode(c);
					else
						target->removeMode(c);
					break;
				}
				// --- t: Topic nur durch ChanOps ---
				case 's':
				{
					if (adding)
						target->addMode(c);
					else
						target->removeMode(c);
					break;
				}
				// --- k: key setzen/entfernen
				case 'w':
				{
					if (adding)
						target->addMode(c);
					else
						target->removeMode(c);
					break;
				}
				case 'o':
				{
					if (adding) {
						// not allowed
					}
					else
						target->removeMode(c);
					break ;
				}
				default:
				{
					networking::sendMessage(
						user.getFd(),
						{ networking::ERR_UMODEUNKNOWNFLAG }
					);
					break;
				}
			}
		}
	}
}

}

/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   NICK.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 08:21:19 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/10 13:02:17 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include"commands.hpp"
#include"networking.hpp"
#include"utils.hpp"

void commands::NICK(User& user, std::list<std::string> arguments) {
	if (arguments.empty()) {
		networking::sendMessage(user.getFd(), {networking::ERR_NONICKNAMEGIVEN, user.nickname, "No nickname given"});
		return;
	}
	std::string nick = arguments.front();
	arguments.pop_front();
	if (!isValidNickname(nick)) {
		networking::sendMessage(user.getFd(), {networking::ERR_ERRONEUSNICKNAME, user.nickname, "Invalid nickname"});
		return;
	}
	std::unordered_map<int, User*> userMap = server.getUsers();
	for (const auto& [fd, existingUser] : userMap) {
		if ( nick == existingUser -> nickname) {
			if(existingUser -> getStatus() == OFFLINE) {
				user.nickname = nick;
				// server.removeUser(existingUser);
			} else {
				networking::sendMessage(
					user.getFd(),
					{ networking::ERR_NICKNAMEINUSE,
					nick,
					"Nickname is already in use" }
				);
			}
			return ;
		}
	}
	networking::sendMessage(user.getFd(), {"NICK", nick}, user.nickname);
	user.nickname = nick;
}

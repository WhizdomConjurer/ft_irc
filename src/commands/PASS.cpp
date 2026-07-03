/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   PASS.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 08:21:59 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/06 14:00:16 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"

void commands::PASS(User& user, std::list<std::string> arguments) {
	if(&user == server.getUserByFd(user.getFd()) && user.getStatus() != OFFLINE) {
		networking::sendMessage(user.getFd(), {networking::ERR_ALREADYREGISTRED, user.nickname});
		return;
	}
	if(arguments.front() != "password") {
		networking::sendMessage(user.getFd(), {networking::ERR_PASSWDMISMATCH, user.nickname});
		networking::sendMessage(user.getFd(), {"ERROR", "Password incorrect"});
		networking::disconnectClient(user.getFd());
		return;
	}
	std::cout << user.getFd() << std::endl;
	server.addUser(&user);
}

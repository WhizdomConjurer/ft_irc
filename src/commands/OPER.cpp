/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   OPER.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: thudinh <thudinh@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 08:21:36 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/02 11:02:32 by thudinh          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "commands.hpp"
#include "networking.hpp"

void commands::OPER(User& user, std::list<std::string> arguments) {
	if(user.isServerOperator()) {
		networking::sendMessage(user.getFd(), {networking::RPL_YOUREOPER, user.nickname, "You're already an operator"});
		return;
	}
	std::string name = arguments.front();
	arguments.pop_front();
	std::string password = arguments.front();
	arguments.pop_front();
	const config::node_t* outerAccountList = getNodeById(&server.getConfig(), "operator_accounts");
	if(outerAccountList == NULL || outerAccountList -> list == NULL) {
		networking::sendMessage(user.getFd(), {networking::ERR_PASSWDMISMATCH, user.nickname, "Incorrect password"});
		return;
	}
	const config::list_t* accountList = outerAccountList -> list;
	config::list_t::const_iterator accountIterator = accountList -> begin();
	while(accountIterator != accountList -> end()) {
		if(accountIterator -> list != NULL && accountIterator -> list -> size() >= 2) {
			const config::list_t* list = accountIterator -> list;
			config::list_t::const_iterator listIterator = list -> begin();
			std::string accountName = listIterator -> string;
			listIterator++;
			std::string accountPassword = listIterator -> string;
			listIterator++;
			if(listIterator != list -> end()) {
				while(listIterator != list -> end()) {
					if(listIterator -> list == NULL && user.hostname == listIterator -> string)
						break;
					listIterator++;
				}
				if(listIterator == list -> end()) {
					networking::sendMessage(user.getFd(), {networking::ERR_NOOPERHOST, user.nickname, "Host " + user.hostname + " not in O-lines"});
					return;
				}
			}
			if(accountName == name) {
				if(accountPassword == password) {
					networking::sendMessage(user.getFd(), {networking::RPL_YOUREOPER, user.nickname, "Login as operator successful"});
					user.setOperatorStatus(true);
					server.broadcast(server.getName(), user, {"MODE", user.nickname, "+o"}, "broadcast");
				} else {
					networking::sendMessage(user.getFd(), {networking::ERR_PASSWDMISMATCH, user.nickname, "Incorrect password"});
				}
				return;
			}
		}
		accountIterator++;
	}
	networking::sendMessage(user.getFd(), {networking::ERR_PASSWDMISMATCH, user.nickname, "Incorrect password"});
}

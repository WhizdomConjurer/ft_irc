/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   bot.hpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: reriebsc <reriebsc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 12:30:06 by reriebsc          #+#    #+#             */
/*   Updated: 2025/10/27 14:25:11 by reriebsc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <iostream>
#include <vector>
#include <cstdlib>
#include <netdb.h>
#include <sstream>
#include <ctime>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fstream>
#include <cstring>
#include "player.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>      
#include <cstdlib>  
#include <cctype>
#include <algorithm>
#include <fstream>
#include <csignal>
#include <list>
#include <cerrno>
#include <cstring>
#include "../../includes/networking.hpp"


// Farbcodes (ANSI)
#define RESET  "\033[0m"
#define BOLD   "\033[1m"
#define DIM    "\033[2m"
#define RED    "\033[31m"
#define GRE    "\033[32m"
#define YEL    "\033[33m"
#define BLU    "\033[34m"
#define MAG    "\033[35m"
#define CYA    "\033[36m"

struct SlotResult {
    std::string a;
    std::string b;
    std::string c;
    int payout;
    bool win;
    bool jackpot;
};

class Bot
{
	private:
		std::vector<Player> players;
		std::vector<std::string> vnokat;
		bool Loggedin;
		std::string botnick;
	public:
		Bot();
		Bot(const Bot& other);
		Bot& operator=(const Bot& other);
		~Bot();
	
		//init methods
		void	init(int ircsock);
		Player	*GetPlayer(std::string nickname);
		//send methods
		void	_sendMessage(std::string message, int fd);
		void	send_privmsg(std::string message, std::string UserNick, int ircsock);
		void    send_privmsg_multiline(const std::string& text, const std::string& target, int ircsock);
		//nokat methods
		int		getnokat(std::string filename);
		std::string getnokta(std::vector<std::string> &vnokat, int size);
		void   send_random_nokta(std::string target, int sock);
		//age methods
		int		ParsAge(std::string age);
		void	ageCalculator(std::string age, std::string Nickname,int ircsock);
		//parse methods
		void	getCommand(std::string recived, std::string& nick , std::string &command);
		std::string SplitBuff(std::string buff, std::string &date);
		//game methods
		void	drawBoard(const std::vector<char>& board, std::string UserNick, int ircsock);
		bool	checkWin(const std::vector<char>& board, char player);
		int		PotentialAction(const std::vector<char>& board, char player);
		void	SetMove(std::vector<char>& board, char Player, int move);
		void	setNick(std::string nick);
		void	PlayGame(std::string command, std::string nickname, int ircsock);
		void 	parsePrivmsg(const std::string& line,
                       std::string& nick,
                       std::string& target,
                       std::string& text);
		void    PlayGameChannel(const std::string& command,
                          const std::string& nickname,
                          const std::string& channel,
                          int ircsock);
		SlotResult doSlotSpin();
		void handleSlotCommand(const std::string& subcmd,
                            const std::string& nickname,
                            const std::string& channel,
                            int ircsock);
};

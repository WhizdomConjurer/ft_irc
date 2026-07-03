/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   player.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: reriebsc <reriebsc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 12:34:06 by reriebsc          #+#    #+#             */
/*   Updated: 2025/10/27 14:16:36 by reriebsc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <iostream>
#include <vector>


// Farbcodes (ANSI)
#ifndef RESET
# define RESET  "\033[0m"
# define GRE    "\033[32m"
# define RED    "\033[31m"
# define YEL    "\033[33m"
#endif

class Player
{
	private:
		int movesLeft;
		bool isPlaying;
		std::string nickname;
		std::string cmd;
		int credits;
	public:
		std::vector<char> board;
		Player();
		Player(const Player& other);
		Player& operator=(const Player& other);
		~Player();
	
		void setIsPlaying(bool value);
		void setNickname(std::string nick);
		void setChatAtPos(int pos, char character);
	
		int getMoves() const;
		bool getIsPlaying() const;
		char getChatAtPos(int move) const;
		std::string getNickname() const;
	
		void dicMoves();
		void restMoves();
		    // --- Slot Machine / Economy ---
    	void setCredits(int c);
    	int  getCredits() const;
    	void addCredits(int delta);

};

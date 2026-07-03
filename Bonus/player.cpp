/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   player.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: reriebsc <reriebsc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/22 13:33:26 by reriebsc          #+#    #+#             */
/*   Updated: 2025/10/27 14:21:49 by reriebsc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/player.hpp"
#include <stdexcept>

// ────────────────────────────────────────────────
// Konstruktoren & Zuweisung
// ────────────────────────────────────────────────

Player::Player()
: movesLeft(9),
  isPlaying(false),
  nickname(""),
  cmd(""),
  credits(100),          // 🟩 Startguthaben für Slot Machine
  board(9, '-')          // vorinitialisiertes Spielfeld
{
    std::cout << GRE << "[Player] " << RESET << "created with 9 empty moves and 100 credits.\n";
}

Player::~Player()
{
    std::cout << YEL << "[Player] " << RESET << "destroyed (" << nickname << ")\n";
}

Player::Player(const Player& other)
{
    *this = other;
}

Player& Player::operator=(const Player& other)
{
    if (this != &other)
    {
        this->movesLeft = other.movesLeft;
        this->isPlaying = other.isPlaying;
        this->nickname  = other.nickname;
        this->cmd       = other.cmd;
        this->board     = other.board;
        this->credits   = other.credits;   // 🟩 NEU: Credits mitkopieren
    }
    return *this;
}

// ────────────────────────────────────────────────
// Setter
// ────────────────────────────────────────────────
void Player::setIsPlaying(bool value)
{
    isPlaying = value;
}

void Player::setNickname(std::string nick)
{
    nickname = nick;
}

void Player::setChatAtPos(int pos, char character)
{
    if (pos < 0 || pos >= static_cast<int>(board.size()))
    {
        std::cerr << RED << "[Player] Invalid board index: " << pos << RESET << std::endl;
        return;
    }
    board[pos] = character;
}

// ────────────────────────────────────────────────
// Getter
// ────────────────────────────────────────────────

int Player::getMoves() const
{
    return movesLeft;
}

bool Player::getIsPlaying() const
{
    return isPlaying;
}

char Player::getChatAtPos(int move) const
{
    if (move < 0 || move >= static_cast<int>(board.size()))
        throw std::out_of_range("getChatAtPos: invalid index");
    return board[move];
}

std::string Player::getNickname() const
{
    return nickname;
}

// ────────────────────────────────────────────────
// Game State Management
// ────────────────────────────────────────────────
void Player::dicMoves()
{
    if (movesLeft > 0)
        --movesLeft;
}

void Player::restMoves()
{
    movesLeft = 9;
    board.assign(9, '-');
}

// ────────────────────────────────────────────────
// Slot Machine / Economy
// ────────────────────────────────────────────────
void Player::setCredits(int c)
{
    credits = c;
    if (credits < 0)
        credits = 0;
}

int Player::getCredits() const
{
    return credits;
}

void Player::addCredits(int delta)
{
    credits += delta;
    if (credits < 0)
        credits = 0;
}
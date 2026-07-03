/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   bot.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: reriebsc <reriebsc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/21 13:50:22 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/10 15:09:19 by reriebsc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/bot.hpp"
// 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
// ────────────────────────────────────────────────
// Konstruktoren / Zuweisung
// ────────────────────────────────────────────────
Bot::Bot() : Loggedin(false) {}

Bot::~Bot() {}

Bot::Bot(const Bot& other) { *this = other; }

Bot& Bot::operator=(const Bot& other) 
{
    if (this != &other) 
    {
        this->players  = other.players;
        this->vnokat   = other.vnokat;
        this->Loggedin = other.Loggedin;
        this->botnick  = other.botnick;
    }
    return *this;
}

void Bot::setNick(std::string nick) { botnick = nick; }

// ────────────────────────────────────────────────
// Senden (über deine networking::sendMessage)
// ────────────────────────────────────────────────

// -----------------------------------------------------------
// interne Helper: schreibt alles raus (kein fancy retry,
// aber druckt klaren Fehler falls send() schiefgeht)
static void sendRawOrWarn(int fd, const std::string &out)
{
	ssize_t n = ::send(fd, out.c_str(), out.size(), 0);
	if (n == -1)
	{
		std::cerr << RED << "✗ send() failed: " << RESET
		          << std::strerror(errno) << "\n";
	}
	else
	{
		// nur fürs Debug-Log (nicht an den Server geschickt)
		std::string preview = out;
		// alles nach dem ersten CR/LF nur für Optik rausschneiden
		std::string::size_type cut = preview.find('\r');
		if (cut != std::string::npos)
			preview.erase(cut);
		std::cout << GRE << "→ [SEND] " << RESET << preview << "\n";
	}
}

// -----------------------------------------------------------
// _sendMessage
// Schickt eine rohe IRC-Zeile an den Server.
// Du gibst zum Beispiel "PONG :server" rein oder
// "NICK MyBot" oder "USER MyBot 0 * :My IRC Bot".
// Wir hängen hier IMMER \r\n an, damit du das nicht vergisst.
void Bot::_sendMessage(std::string message, int fd)
{
	// trailing \r\n wegschneiden, falls der Aufrufer sie schon drangehängt hat
	while (!message.empty() && (message[message.size()-1] == '\n' || message[message.size()-1] == '\r'))
		message.erase(message.end() - 1);

	std::string wire = message + "\r\n";
	sendRawOrWarn(fd, wire);
}

// -----------------------------------------------------------
// send_privmsg
// Baut ein klassisches IRC PRIVMSG-Kommando:
//   PRIVMSG <Nick> :<Text>\r\n
// und schickt es raus.
// Wird vom Bot verwendet, um direkt einem User zu antworten.
void Bot::send_privmsg(std::string message, std::string UserNick, int ircsock)
{
	std::string wire = "PRIVMSG " + UserNick + " :" + message + "\r\n";
	sendRawOrWarn(ircsock, wire);

	std::cout << CYA << "• [PRIVMSG] " << RESET
	          << "to " << BOLD << UserNick << RESET
	          << ": " << message << "\n";
}
//void Bot::_sendMessage(std::string message, int fd)
//{
//    while (!message.empty() && (message.back() == '\r' || message.back() == '\n'))
//        message.erase(message.end() - 1);
//
//    std::list<std::string> args;
//    args.push_back(message);
//
//    ssize_t n = networking::sendMessage(fd, args, "\r\n");
//    if (n < 0) 
//    {
//        std::cerr << RED << "✗ [Send] " << RESET
//                  << "failed: " << std::strerror(errno) << "\n";
//    }
//
//    else 
//    {
//        std::cout << GRE << "→ [Send] " << RESET << message << "\n";
//    }
//}
//
//void Bot::send_privmsg(std::string message, std::string UserNick, int ircsock)
//{
//    std::list<std::string> args;
//    args.push_back("PRIVMSG");
//    args.push_back(UserNick);
//    args.push_back(":" + message);
//
//    ssize_t n = networking::sendMessage(ircsock, args, "\r\n");
//    if (n < 0) 
//    {
//        std::cerr << RED << "✗ [PRIVMSG] " << RESET
//                  << "to " << UserNick << " failed: " << std::strerror(errno) << "\n";
//        return;
//    }
//
//    std::cout << CYA << "• [PRIVMSG] " << RESET
//              << "to " << BOLD << UserNick << RESET
//              << ": " << message << "\n";
//}

void Bot::send_privmsg_multiline(const std::string& text, const std::string& target, int ircsock)
{
    std::istringstream ss(text);
    std::string line;
    while (std::getline(ss, line)) 
    {
        if (!line.empty() && line.back() == '\r') line.erase(line.end()-1);
        send_privmsg(line, target, ircsock);
    }
}


// ────────────────────────────────────────────────
// Lädt alle Zeilen aus Datei in vnokat
// ────────────────────────────────────────────────
int Bot::getnokat(std::string filename)
{
    std::ifstream file(filename.c_str());
    if (!file.is_open()) 
    {
        std::cerr << RED << "✗ [nokta] " << RESET
                  << "Failed to open file: " << filename << std::endl;
        return 0;
    }

    vnokat.clear();
    std::string line;
    int count = 0;

    while (std::getline(file, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.erase(line.end() - 1);

        if (line.find_first_not_of(" \t") == std::string::npos)
            continue;

        vnokat.push_back(line);
        ++count;
    }
    file.close();

    if (count == 0) 
    {
        std::cerr << YEL << "⚠ [nokta] " << RESET
                  << "File '" << filename << "' contains no valid lines.\n";
        return 0;
    }

    std::cout << GRE << "✓ [nokta] " << RESET
              << "Loaded " << count << " phrases from " << filename << "\n";
    return 1;
}

// ────────────────────────────────────────────────
// Gibt eine zufällige Zeile aus vnokat zurück
// ────────────────────────────────────────────────
std::string Bot::getnokta(std::vector<std::string> &vnokat, int size)
{
    if (vnokat.empty() || size <= 0)
        return "[nokta: empty]";

    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(NULL)));
        seeded = true;
    }

    int index = std::rand() % size;
    return vnokat[index];
}

void Bot::send_random_nokta(std::string target, int sock)
{
    std::string msg = getnokta(vnokat, vnokat.size());
    send_privmsg(msg, target, sock);
}


// ──────────────────────────────
// kleine Helper (anonyme NS)
// ──────────────────────────────
namespace {
    inline bool is_digit_str(const std::string& s) 
    {
        if (s.empty()) return false;
        for (std::string::size_type i = 0; i < s.size(); ++i)
            if (!std::isdigit(static_cast<unsigned char>(s[i])))
                return false;
        return true;
    }
    
    inline bool is_leap(int y) 
    {
        return ((y % 4 == 0) && (y % 100 != 0)) || (y % 400 == 0);
    }
    
    inline int days_in_month(int y, int m) 
    {
        static const int d[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
        if (m == 2) return is_leap(y) ? 29 : 28;
        return d[m-1];
    }

    inline std::string ltrim(std::string s)
    {
        std::string::size_type i = 0;
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
        return s.substr(i);
    }
    
    inline std::string rtrim(std::string s)
    {
        if (s.empty()) 
            return s;
        std::string::size_type i = s.size()-1;
        while (i != (std::string::size_type)-1 && std::isspace(static_cast<unsigned char>(s[i]))) 
        {
            if (i == 0) return std::string();
            --i;
        }
        return s.substr(0, i+1);
    }
    inline std::string trim(std::string s){ return rtrim(ltrim(s)); }
}

// ──────────────────────────────
// AGE — Validierung
// ──────────────────────────────
int Bot::ParsAge(std::string age)
{
    // Erwartet exakt "YYYY-MM-DD"
    // 1) Form, 2) nur Ziffern, 3) gültige Werte inkl. Schaltjahr,
    // 4) nicht in der Zukunft, 5) Jahr >= 1900

    // Schnell-Checks Länge & Bindestriche an Position 4 und 7
    if (age.size() != 10 || age[4] != '-' || age[7] != '-') 
        return 0;

    const std::string yearS  = age.substr(0, 4);
    const std::string monthS = age.substr(5, 2);
    const std::string dayS   = age.substr(8, 2);

    if (!is_digit_str(yearS) || !is_digit_str(monthS) || !is_digit_str(dayS))
        return 0;

    const int y = std::atoi(yearS.c_str());
    const int m = std::atoi(monthS.c_str());
    const int d = std::atoi(dayS.c_str());

    if (y < 1900) 
        return 0;
    if (m < 1 || m > 12)
        return 0;

    const int dim = days_in_month(y, m);
    if (d < 1 || d > dim) 
        return 0;

    // Datum darf nicht in der Zukunft liegen
    std::time_t now_t = std::time(NULL);
    std::tm* now = std::localtime(&now_t);
    if (!now)
        return 0;

    const int Y = now->tm_year + 1900;
    const int M = now->tm_mon + 1;
    const int D = now->tm_mday;

    if (y > Y)
        return 0;
    if (y == Y && m > M)
        return 0;
    if (y == Y && m == M && d > D)
        return 0;

    return 1;
}

// ──────────────────────────────
void Bot::ageCalculator(std::string age, std::string Nickname, int ircsock)
{
    // Validierung
    if (!ParsAge(age)) 
    {
        send_privmsg("Invalid date. Usage: age YYYY-MM-DD", Nickname, ircsock);
        return;
    }

    // parse Y/M/D sicher (wir wissen: length und digits ok)
    const int y = std::atoi(age.substr(0,4).c_str());
    const int m = std::atoi(age.substr(5,2).c_str());
    const int d = std::atoi(age.substr(8,2).c_str());

    // Jetzt und Geburtstag als tm
    std::time_t now_t = std::time(NULL);
    std::tm now = *std::localtime(&now_t);

    //std::tm birth = std::tm();
    //birth.tm_year = y - 1900;
    //birth.tm_mon  = m - 1;
    //birth.tm_mday = d;
    //birth.tm_hour = 0; birth.tm_min = 0; birth.tm_sec = 0;

    // Jahre/Monate/Tage exakt (ohne 365.25/30.44-Näherungen)
    int years  = now.tm_year + 1900 - y;
    int months = now.tm_mon + 1 - m; 
    int days   = now.tm_mday - d;

    if (days < 0) 
    {
        int prevMonth = (now.tm_mon + 1) - 1; 
        int prevYear  = now.tm_year + 1900;
        if (prevMonth == 0) { prevMonth = 12; --prevYear; }
        days += days_in_month(prevYear, prevMonth);
        --months;
    }

    if (months < 0) 
    {
        months += 12;
        --years;
    }

    if (years < 0) 
    {
        // sollte durch ParsAge ausgeschlossen sein, aber zur Sicherheit:
        send_privmsg("Invalid date (in the future).", Nickname, ircsock);
        return;
    }

    std::ostringstream out;
    out << "Your Age is: " << years << " years, " << months << " months, " << days << " days";
    send_privmsg(out.str(), Nickname, ircsock);
}

// ──────────────────────────────
// Parsing Methodes
// ──────────────────────────────
void Bot::getCommand(std::string recived, std::string& nick, std::string& command)
{
    nick.clear();
    command.clear();

    // typisches Format:
    // :nick!user@host PRIVMSG <target> :text...
    if (recived.empty()) 
        return;

    // Prefix entfernen
    if (recived[0] == ':')
        recived.erase(recived.begin());

    // Nick bis '!' (falls vorhanden), sonst bis erstes Leerzeichen
    std::string::size_type excl = recived.find('!');
    std::string::size_type sp   = recived.find(' ');
    if (excl != std::string::npos)
        nick = recived.substr(0, excl);
    else if (sp != std::string::npos)
        nick = recived.substr(0, sp);
    else
        nick = recived; // Fallback

    // Trailing-Text ab erstem " :"
    std::string::size_type colon = recived.find(" :");
    if (colon == std::string::npos) 
    {
        // Manche Server senden " :text" ohne Leerzeichen vor dem ':'
        colon = recived.find(':');
        if (colon == std::string::npos) 
        {
            command.clear();
            return;
        }
    }
    command = recived.substr(colon + 1);
    if (!command.empty() && command[0] == ' ')
        command.erase(command.begin());
}


std::string Bot::SplitBuff(std::string buff, std::string &date)
{
    buff = trim(buff);
    std::string token;
    std::string::size_type sp = buff.find(' ');
    if (sp == std::string::npos) {
        // nur ein Wort
        token = buff;
        date.clear();
        return token;
    }
    token = buff.substr(0, sp);
    date  = trim(buff.substr(sp + 1));
    return token;
}


// ──────────────────────────────
// TicTacToe Methodes
// ──────────────────────────────
namespace {
    // Alle Gewinnkombinationen (Index im 9er-Board)
    static const int WIN[8][3] = {
        {0,1,2},{3,4,5},{6,7,8}, // Reihen
        {0,3,6},{1,4,7},{2,5,8}, // Spalten
        {0,4,8},{2,4,6}          // Diagonalen
    };

    inline bool isFree(const std::vector<char>& b, int i) {
        return i >= 0 && i < 9 && b[i] == '-';
    }

    inline void seed_once() {
        static bool done = false;
        if (!done) { std::srand(static_cast<unsigned int>(std::time(NULL))); done = true; }
    }

    // Zufälliges Element aus Kandidaten (falls mehrere gleichgute Züge)
    int pick_random(const std::vector<int>& cand) {
        if (cand.empty()) return -1;
        seed_once();
        return cand[ std::rand() % cand.size() ];
    }

    // Nette Board-Visualisierung: leere Felder als 1..9 zeigen
    inline char displayCell(char c, int idx) {
        return (c == '-') ? static_cast<char>('1' + idx) : c;
    }
}

// ──────────────────────────────
// game Methodes
// ──────────────────────────────
void Bot::drawBoard(const std::vector<char>& board, std::string UserNick, int ircsock)
{
    std::stringstream grid;

    grid << "-----------\n";
    for (int i = 0; i < 9; ++i) 
    {
        grid << " " << displayCell(board[i], i) << " ";
        if (i == 2 || i == 5)       grid << "\n-----------\n";
        else if (i == 8)            grid << "\n";
        else                        grid << "|";
    }
    grid << "-----------\n";

    // Zeilenweise schicken (sicher & simpel)
    std::string line;
    while (std::getline(grid, line)) 
    {
        if (!line.empty() && line[line.size()-1] == '\r') line.erase(line.end()-1);
        send_privmsg(line, UserNick, ircsock);
    }
}

bool Bot::checkWin(const std::vector<char>& board, char player)
{
    for (int k = 0; k < 8; ++k) 
    {
        int a = WIN[k][0], b = WIN[k][1], c = WIN[k][2];
        if (board[a] == player && board[b] == player && board[c] == player)
            return true;
    }
    return false;
}

int Bot::PotentialAction(const std::vector<char>& board, char player)
{
    // Gibt eine gewinn-/block-Position zurück, falls der Spieler in 1 Zug
    // eine Dreierreihe vervollständigen kann, sonst -1.
    for (int k = 0; k < 8; ++k) 
    {
        int a = WIN[k][0], b = WIN[k][1], c = WIN[k][2];

        // a frei?
        if (board[a] == '-' && board[b] == player && board[c] == player) return a;
        // b frei?
        if (board[b] == '-' && board[a] == player && board[c] == player) return b;
        // c frei?
        if (board[c] == '-' && board[a] == player && board[b] == player) return c;
    }
    return -1;
}

void Bot::SetMove(std::vector<char>& board, char Player, int /*move*/)
{
    // Player == 'O' (Computer). Gegner ist dann 'X'.
    const char Opp = (Player == 'O') ? 'X' : 'O';

    // 1) Gewinnzug nehmen
    int pos = PotentialAction(board, Player);
    if (pos != -1) { board[pos] = Player; return; }

    // 2) Blocken, falls der Gegner gewinnen könnte
    pos = PotentialAction(board, Opp);
    if (pos != -1) { board[pos] = Player; return; }

    // 3) Mitte bevorzugen
    if (isFree(board, 4)) { board[4] = Player; return; }

    // 4) Eine der Ecken
    {
        std::vector<int> corners;
        if (isFree(board, 0)) corners.push_back(0);
        if (isFree(board, 2)) corners.push_back(2);
        if (isFree(board, 6)) corners.push_back(6);
        if (isFree(board, 8)) corners.push_back(8);
        int pick = pick_random(corners);
        if (pick != -1) { board[pick] = Player; return; }
    }

    // 5) Kanten
    {
        std::vector<int> edges;
        if (isFree(board, 1)) edges.push_back(1);
        if (isFree(board, 3)) edges.push_back(3);
        if (isFree(board, 5)) edges.push_back(5);
        if (isFree(board, 7)) edges.push_back(7);
        int pick = pick_random(edges);
        if (pick != -1) { board[pick] = Player; return; }
    }

    // 6) Fallback (sollte nie nötig sein)
    for (int i = 0; i < 9; ++i) 
    {
        if (isFree(board, i)) { board[i] = Player; return; }
    }
}

void Bot::PlayGame(std::string command, std::string nickname, int ircsock)
{
    Player* plyr = GetPlayer(nickname);

    // Neues Spiel starten
    if (command == "play" && !plyr) 
    {
        Player player;
        player.setIsPlaying(true);
        player.setNickname(nickname);
        players.push_back(player);

        send_privmsg("Welcome to (X | O) Game!",  nickname, ircsock);
        send_privmsg("YOU : X | Computer: O",     nickname, ircsock);
        drawBoard(players.back().board, nickname, ircsock);
        return;
    }
    // Spiel neu starten, falls vorhanden aber inaktiv
    if (command == "play" && plyr && !plyr->getIsPlaying()) 
    {
        plyr->restMoves();
        plyr->setIsPlaying(true);

        send_privmsg("Welcome to (X | O) Game!",  nickname, ircsock);
        send_privmsg("YOU : X | Computer: O",     nickname, ircsock);
        drawBoard(plyr->board, nickname, ircsock);
        return;
    }

    // Laufendes Spiel?
    if (plyr && plyr->getIsPlaying())
    {
        // Erwartet genau eine Ziffer 1..9
        if (command.empty() || command.size() != 1 || !std::isdigit(static_cast<unsigned char>(command[0]))) 
        {
            send_privmsg("Invalid move. Type a number 1-9 (or 'exit' to quit).", nickname, ircsock);
            drawBoard(plyr->board, nickname, ircsock);
            return;
        }

        const int pos = (command[0] - '0') - 1; // 1..9 → 0..8
        // Feld frei?
        if (pos < 0 || pos >= 9 || plyr->getChatAtPos(pos) != '-') 
        {
            send_privmsg("Invalid move. Field not available.", nickname, ircsock);
            drawBoard(plyr->board, nickname, ircsock);
            return;
        }

        // Spielerzug
        plyr->setChatAtPos(pos, 'X');
        drawBoard(plyr->board, nickname, ircsock);
        plyr->dicMoves();

        // Gewonnen oder voll?
        if (checkWin(plyr->board, 'X') || !plyr->getMoves()) 
        {
            if (!plyr->getMoves() && !checkWin(plyr->board, 'X'))
                send_privmsg("It's a draw! 🙂", nickname, ircsock);
            else
                send_privmsg("YOU win! 😁", nickname, ircsock);

            plyr->setIsPlaying(false);
            plyr->restMoves(); // Board+Moves resetten
            return;
        }

        // Computerzug
        send_privmsg("Computer's turn ...", nickname, ircsock);
        ::sleep(1);
        SetMove(plyr->board, 'O', plyr->getMoves());
        drawBoard(plyr->board, nickname, ircsock);

        if (checkWin(plyr->board, 'O') || !plyr->getMoves()) 
        {
            if (!plyr->getMoves() && !checkWin(plyr->board, 'O'))
                send_privmsg("It's a draw! 🙂", nickname, ircsock);
            else
                send_privmsg("Computer wins! 🤖", nickname, ircsock);

            plyr->setIsPlaying(false);
            plyr->restMoves();
            return;
        }

        plyr->dicMoves();
        return;
    }

    // Kein Spielzustand & kein "play"
    if (command == "exit" && plyr && plyr->getIsPlaying()) 
    {
        plyr->setIsPlaying(false);
        plyr->restMoves();
        send_privmsg("Game Closed!", nickname, ircsock);
        return;
    }

    send_privmsg("Invalid command. Try 'play' to start, or 'exit' to stop.", nickname, ircsock);
}

void Bot::PlayGameChannel(const std::string& command,
                          const std::string& nickname,
                          const std::string& channel,
                          int ircsock)
{
    Player* plyr = GetPlayer(nickname);

    // --- neues Spiel starten ---
    if (command == "play" && !plyr)
    {
        Player p;
        p.setIsPlaying(true);
        p.setNickname(nickname);
        players.push_back(p);
        plyr = &players.back();

        send_privmsg("[" + nickname + "] Welcome to (X | O) Game!", channel, ircsock);
        send_privmsg("[" + nickname + "] YOU : X | Computer: O",   channel, ircsock);
        drawBoard(plyr->board, channel, ircsock); // drawBoard kann schon an target senden
        return;
    }

    // falls Spieler existiert aber nicht aktiv war -> reaktivieren
    if (command == "play" && plyr && !plyr->getIsPlaying())
    {
        plyr->restMoves();
        plyr->setIsPlaying(true);

        send_privmsg("[" + nickname + "] Welcome back to (X | O) Game!", channel, ircsock);
        send_privmsg("[" + nickname + "] YOU : X | Computer: O",        channel, ircsock);
        drawBoard(plyr->board, channel, ircsock);
        return;
    }

    // Spieler will beenden?
    if (command == "exit" && plyr && plyr->getIsPlaying())
    {
        plyr->setIsPlaying(false);
        plyr->restMoves();
        send_privmsg("[" + nickname + "] Game Closed!", channel, ircsock);
        return;
    }

    // hat gar kein Spiel aber versucht was anderes
    if (!plyr || !plyr->getIsPlaying())
    {
        // Ignorieren oder Hinweis geben
        send_privmsg("[" + nickname + "] No active game. Type 'play' to start.", channel, ircsock);
        return;
    }

    // ab hier: aktives Spiel -> command muss ein Move sein
    if (command.size() != 1 ||
        !std::isdigit(static_cast<unsigned char>(command[0])))
    {
        send_privmsg("[" + nickname + "] Invalid move. Type a number 1-9 (or 'exit' to quit).", channel, ircsock);
        drawBoard(plyr->board, channel, ircsock);
        return;
    }

    const int pos = (command[0] - '0') - 1; // '1'..'9' -> 0..8
    if (pos < 0 || pos >= 9 || plyr->getChatAtPos(pos) != '-')
    {
        send_privmsg("[" + nickname + "] Invalid move. Field not available.", channel, ircsock);
        drawBoard(plyr->board, channel, ircsock);
        return;
    }

    // Spieler setzt 'X'
    plyr->setChatAtPos(pos, 'X');
    drawBoard(plyr->board, channel, ircsock);
    plyr->dicMoves();

    // Sieg / unentschieden?
    if (checkWin(plyr->board, 'X') || !plyr->getMoves())
    {
        if (!plyr->getMoves() && !checkWin(plyr->board, 'X'))
            send_privmsg("[" + nickname + "] It's a draw! 🙂", channel, ircsock);
        else
            send_privmsg("[" + nickname + "] YOU win! 😁", channel, ircsock);

        plyr->setIsPlaying(false);
        plyr->restMoves();
        return;
    }

    // Bot-Zug
    send_privmsg("[" + nickname + "] Computer's turn ...", channel, ircsock);
    ::sleep(1);
    SetMove(plyr->board, 'O', plyr->getMoves());
    drawBoard(plyr->board, channel, ircsock);

    if (checkWin(plyr->board, 'O') || !plyr->getMoves())
    {
        if (!plyr->getMoves() && !checkWin(plyr->board, 'O'))
            send_privmsg("[" + nickname + "] It's a draw! 🙂", channel, ircsock);
        else
            send_privmsg("[" + nickname + "] Computer wins! 🤖", channel, ircsock);

        plyr->setIsPlaying(false);
        plyr->restMoves();
        return;
    }

    plyr->dicMoves();
}
//
//static const char* symbols[] = {
//    "🍒", "🍋", "🍇", "🔔", "⭐", "7"
//};
//static const int NUM_SYMS = 6;

static int bot_rand_int(int maxExclusive)
{
    static bool seeded = false;
    if (!seeded) {
        std::srand(static_cast<unsigned int>(std::time(NULL)));
        seeded = true;
    }
    return std::rand() % maxExclusive;
}

SlotResult Bot::doSlotSpin()
{
    SlotResult r;

    // pick 3 random symbols
    const char* symbols[] = { "🍒","🍋","🍇","🔔","⭐","7" };
    const int NUM_SYMS = 6;

    r.a = symbols[ bot_rand_int(NUM_SYMS) ];
    r.b = symbols[ bot_rand_int(NUM_SYMS) ];
    r.c = symbols[ bot_rand_int(NUM_SYMS) ];

    r.win = false;
    r.jackpot = false;
    r.payout = 0;

    // simple rules:
    // - drei gleiche "7"  -> jackpot +100
    // - drei gleiche sonst -> +50
    // - zwei gleiche       -> +20
    // - sonst              -> 0
    if (r.a == r.b && r.b == r.c) {
        if (r.a == "7") {
            r.jackpot = true;
            r.win = true;
            r.payout = 100;
        } else {
            r.win = true;
            r.payout = 50;
        }
    } else if (r.a == r.b || r.a == r.c || r.b == r.c) {
        r.win = true;
        r.payout = 20;
    }

    return r;
}

void Bot::handleSlotCommand(const std::string& subcmd,
                            const std::string& nickname,
                            const std::string& channel,
                            int ircsock)
{
    // Hole oder erstelle Player
    Player* plyr = GetPlayer(nickname);
    if (!plyr)
    {
        Player p;
        p.setNickname(nickname);
        p.setIsPlaying(false);
        // credits wird im Player-Konstruktor auf 100 gesetzt
        players.push_back(p);
        plyr = &players.back();
    }

    // "slot" -> nur Kontostand anzeigen + Hilfe
    if (subcmd == "" || subcmd == "status")
    {
        std::ostringstream msg;
        msg << "[" << nickname << "] Balance: "
            << plyr->getCredits()
            << " credits. Use 'slot spin' (cost 10) or 'slot reset'.";
        send_privmsg(msg.str(), channel, ircsock);
        return;
    }

    // "slot reset" -> wieder auf 100 setzen
    if (subcmd == "reset")
    {
        plyr->setCredits(100);
        std::ostringstream msg;
        msg << "[" << nickname << "] Balance reset to 100.";
        send_privmsg(msg.str(), channel, ircsock);
        return;
    }

    // "slot spin" -> spielen
    if (subcmd == "spin")
    {
        const int cost = 10;
        if (plyr->getCredits() < cost)
        {
            std::ostringstream msg;
            msg << "[" << nickname << "] You're broke. Type 'slot reset' to get 100 credits.";
            send_privmsg(msg.str(), channel, ircsock);
            return;
        }

        // zieh Einsatz ab
        plyr->addCredits(-cost);

        SlotResult r = doSlotSpin();

        // Gewinn gutschreiben
        if (r.win)
            plyr->addCredits(r.payout);

        // Ausgabe in den Channel
        {
            std::ostringstream row;
            row << "[" << nickname << "] 🎰 | " << r.a << " | " << r.b << " | " << r.c << " |";
            send_privmsg(row.str(), channel, ircsock);
        }

        if (r.win)
        {
            std::ostringstream winmsg;
            if (r.jackpot)
                winmsg << "[" << nickname << "] JACKPOT! +" << r.payout << " credits";
            else
                winmsg << "[" << nickname << "] Win! +" << r.payout << " credits";
            send_privmsg(winmsg.str(), channel, ircsock);
        }
        else
        {
            std::ostringstream losemsg;
            losemsg << "[" << nickname << "] No win. -" << cost << " credits.";
            send_privmsg(losemsg.str(), channel, ircsock);
        }

        {
            std::ostringstream bal;
            bal << "[" << nickname << "] Balance: " << plyr->getCredits();
            send_privmsg(bal.str(), channel, ircsock);
        }

        return;
    }

    // unbekanntes subcmd
    {
        std::ostringstream msg;
        msg << "[" << nickname << "] Usage: 'slot', 'slot spin', 'slot reset'";
        send_privmsg(msg.str(), channel, ircsock);
    }
}


// ──────────────────────────────
// Init Methodes
// ──────────────────────────────
namespace {
    // Zerlegt einen Buffer an \r\n in einzelne IRC-Linien.
    // Reste, die keine vollständige Linie bilden, bleiben in 'buffer'.
    static void drainLines(std::string& buffer, std::vector<std::string>& out)
    {
        std::string::size_type pos;
        while ((pos = buffer.find("\r\n")) != std::string::npos) 
        {
            out.push_back(buffer.substr(0, pos));
            buffer.erase(0, pos + 2);
        }
    }

    // Prüft, ob eine Serverzeile der numerische Welcome (001) für 'nick' ist.
    static bool isWelcome001(const std::string& line, const std::string& nick)
    {
        // Beispiele:
        //  :server 001 nick :Welcome to the Internet Relay Network ...
        // Wir prüfen auf " 001 " und auf ' nick ' bzw. ' nick:' nach der Zahl.
        if (line.find(" 001 ") == std::string::npos) return false;

        // Suche das Token direkt nach 001
        // Einfache Heuristik: "... 001 <nick> :" oder "... 001 <nick> "
        std::string::size_type p = line.find(" 001 ");
        if (p == std::string::npos) return false;
        p += 5; // hinter " 001 "

        // hole den Rest
        std::string rest = line.substr(p);
        // erstes Wort im Rest ist der Nick
        std::istringstream ss(rest);
        std::string nickToken; ss >> nickToken;

        return (nickToken == nick);
    }

    // Holt PING-Payload „:payload“ → gibt den String nach ':' zurück (oder leer)
    static std::string pingPayload(const std::string& line)
    {
        // PING :server.name
        std::string::size_type c = line.find(':');
        if (c == std::string::npos) return "";
        return line.substr(c + 1);
    }
}

//---------------------------------------------------init methods
Player *Bot::GetPlayer(std::string nickname)
{
    for (size_t i = 0; i < players.size(); ++i)
        if (players[i].getNickname() == nickname)
            return &players[i];
    return NULL;
}

void Bot::parsePrivmsg(const std::string& line,
                       std::string& nick,
                       std::string& target,
                       std::string& text)
{
    nick.clear();
    target.clear();
    text.clear();

    // Beispiel A (standard):
    // :nick!user@host PRIVMSG #test :hello world
    //
    // Beispiel B (euer Server aktuell?):
    // :nick #test :hello world
    //
    // Wichtig: Es kann sein, dass kein "PRIVMSG" Keyword kommt.

    std::string s = line;

    // 1. führenden ':' killen
    if (!s.empty() && s[0] == ':')
        s.erase(0, 1);

    // 2. nick = erstes token bis space
    std::string::size_type sp = s.find(' ');
    if (sp == std::string::npos) {
        // keine Spaces? dann können wir eh nix tun
        return;
    }
    std::string firstToken = s.substr(0, sp); // z.B. "reriebsc" oder "reriebsc!user@host"
    // nick ist bis '!' falls vorhanden
    std::string::size_type excl = firstToken.find('!');
    if (excl != std::string::npos)
        nick = firstToken.substr(0, excl);
    else
        nick = firstToken;

    // rest weiterverarbeiten
    s.erase(0, sp + 1); // alles nach dem ersten Space behalten

    // Jetzt gibt's zwei mögliche Formen:
    // A) beginnt mit "PRIVMSG "
    // B) beginnt direkt mit "#channel " oder "botnick "
    //
    // Wir checken zuerst ob s mit "PRIVMSG " anfängt.
    if (s.compare(0, 8, "PRIVMSG ") == 0) {
        // skip "PRIVMSG "
        s.erase(0, 8);
    }

    // egal ob wir "PRIVMSG " entfernt haben oder nicht:
    // jetzt sollte am Anfang das target stehen
    // target = bis zum nächsten Space
    sp = s.find(' ');
    if (sp == std::string::npos) {
        // kein Space? Dann gibt's evtl. keinen body -> abort
        return;
    }
    target = s.substr(0, sp); // z.B. "#test" oder "bot"
    s.erase(0, sp + 1);

    // jetzt sollte normalerweise ":" kommen vor der message
    // z.B. ":nokta"
    if (!s.empty() && s[0] == ':')
        s.erase(0, 1);

    // was übrig bleibt ist die eigentliche Message
    text = s;

    // trim leading/trailing spaces bei text
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text[0])))
        text.erase(text.begin());
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text[text.size()-1])))
        text.erase(text.end()-1);
}


void Bot::init(int ircsock)
{
    std::string inbuf;           
    char buf[2048];              
    Loggedin = false;

    std::cout << GRE << "[init] " << RESET << "Entering bot loop.\n";

    for (;;)
    {
        std::memset(buf, 0, sizeof(buf));
        ssize_t n = ::recv(ircsock, buf, sizeof(buf) - 1, 0);
        if (n <= -1) 
        {
            std::cout << YEL << "[init] " << RESET << "Socket closed / recv <= 0.\n";
            break;
        }

        inbuf.append(buf, n);

        std::vector<std::string> lines;
        drainLines(inbuf, lines);

        for (size_t li = 0; li < lines.size(); ++li)
        {
            std::string line = lines[li];
            if (line.empty()) 
                continue;

            // --- 1) PING -> PONG ---
            if (line.compare(0, 4, "PING") == 0) 
            {
                std::string payload = pingPayload(line);
                if (payload.empty()) payload = "pong";
                _sendMessage("PONG :" + payload + "\r\n", ircsock);
                continue;
            }

            // --- 2) Login-state ---
            if (!Loggedin)
            {
                if (isWelcome001(line, botnick))
                {
                    Loggedin = true;
                    std::cout << GRE << "[init] " << RESET
                              << "Logged in via 001.\n";
                    continue;
                }

                bool looksLike376 = false;
                if (line.size() > 4 && line.compare(0, 4, "376 ") == 0)
                    looksLike376 = true;
                if (line.find(" 376 ") != std::string::npos)
                    looksLike376 = true;

                if (looksLike376 && line.find(botnick) != std::string::npos)
                {
                    Loggedin = true;
                    std::cout << GRE << "[init] " << RESET
                              << "Logged in via 376 (end of MOTD).\n";
                    continue;
                }
            }

            // Vor Login nur loggen
            if (!Loggedin) 
            {
                std::cout << CYA << "[server] " << RESET << line << "\n";
                continue;
            }

            // --- 3) PRIVMSG / Channel text ---
            if (line.find("PRIVMSG") != std::string::npos )//|| line.find('#') != std::string::npos)
            {
                std::string sender, target, body;
                parsePrivmsg(line, sender, target, body);
            
                std::cout << MAG << "[PRIVMSG] from=" << sender
                          << " to=" << target
                          << " body=\"" << body << "\"" << RESET << "\n";
            
                if (sender.empty() || body.empty())
                    continue;
            
                // ===== Channel commands =====
                if (!target.empty() && target[0] == '#')
                {
                    // slot machine
                    if (body == "slot")
                    {
                        handleSlotCommand("", sender, target, ircsock);
                        continue;
                    }
                    else if (body == "slot spin")
                    {
                        handleSlotCommand("spin", sender, target, ircsock);
                        continue;
                    }
                    else if (body == "slot reset")
                    {
                        handleSlotCommand("reset", sender, target, ircsock);
                        continue;
                    }
                    // 1) nokta öffentlich
                    if (body == "nokta" || body == "!nokta")
                    {
                        if (!vnokat.empty())
                            send_privmsg(getnokta(vnokat, vnokat.size()), target, ircsock);
                        else
                            send_privmsg("[nokta: empty]", target, ircsock);
                        continue;
                    }
                
                    // 2) age öffentlich
                    if (body.find("age") == 0)
                    {
                        std::string date;
                        SplitBuff(body, date); // body "age 1990-05-12" -> date = "1990-05-12"
                    
                        if (!ParsAge(date))
                        {
                            send_privmsg("[" + sender + "] Usage: age YYYY-MM-DD", target, ircsock);
                            continue;
                        }
                    
                        // Alter berechnen (gleich wie vorher)
                        int y = std::atoi(date.substr(0,4).c_str());
                        int m = std::atoi(date.substr(5,2).c_str());
                        int d = std::atoi(date.substr(8,2).c_str());
                    
                        std::time_t now_t = std::time(NULL);
                        std::tm now = *std::localtime(&now_t);
                    
                        int years  = (now.tm_year + 1900) - y;
                        int months = (now.tm_mon + 1)     - m;
                        int days   = now.tm_mday          - d;
                    
                        if (days < 0)
                        {
                            int prevMonth = (now.tm_mon + 1) - 1;
                            int prevYear  = now.tm_year + 1900;
                            if (prevMonth == 0) { prevMonth = 12; --prevYear; }
                        
                            days += days_in_month(prevYear, prevMonth);
                            --months;
                        }
                    
                        if (months < 0)
                        {
                            months += 12;
                            --years;
                        }
                    
                        std::ostringstream out;
                        out << "[" << sender << "] "
                            << "is " 
                            << years  << " years, "
                            << months << " months, "
                            << days   << " days old.";
                    
                        send_privmsg(out.str(), target, ircsock);
                        continue;
                    }
                
                    // 3) TicTacToe im Channel
                
                    // start / restart
                    if (body == "play" || body == "!play")
                    {
                        PlayGameChannel("play", sender, target, ircsock);
                        continue;
                    }
                
                    // exit game
                    if (body == "exit")
                    {
                        PlayGameChannel("exit", sender, target, ircsock);
                        continue;
                    }
                
                    // moves 1..9
                    if (body.size() == 1 && std::isdigit(static_cast<unsigned char>(body[0])))
                    {
                        PlayGameChannel(body, sender, target, ircsock);
                        continue;
                    }
                
                    // Sonst nix gemacht
                    continue;
                }

            
                // ===== Direct message to bot =====
                if (target == botnick)
                {
                    Player* plyr = GetPlayer(sender);
                
                    // age per DM -> private Antwort über ageCalculator
                    if (body.find("age") == 0)
                    {
                        if (plyr && plyr->getIsPlaying())
                        {
                            plyr->setIsPlaying(false);
                            plyr->restMoves();
                            send_privmsg("Game Closed!", sender, ircsock);
                        }
                    
                        std::string date;
                        SplitBuff(body, date);
                        ageCalculator(date, sender, ircsock); // schickt PRIVMSG <sender> :...
                        continue;
                    }
                
                    // nokta per DM
                    if (body == "nokta")
                    {
                        if (plyr && plyr->getIsPlaying())
                        {
                            plyr->setIsPlaying(false);
                            plyr->restMoves();
                            send_privmsg("Game Closed!", sender, ircsock);
                        }
                    
                        if (!vnokat.empty())
                            send_privmsg(getnokta(vnokat, vnokat.size()), sender, ircsock);
                        else
                            send_privmsg("[nokta: empty]", sender, ircsock);
                    
                        continue;
                    }
                
                    // exit per DM
                    if (body == "exit" && plyr && plyr->getIsPlaying())
                    {
                        plyr->setIsPlaying(false);
                        plyr->restMoves();
                        send_privmsg("Game Closed!", sender, ircsock);
                        continue;
                    }
                
                    // TicTacToe Moves / "play" per DM
                    PlayGame(body, sender, ircsock);
                    continue;
                }
            }

            // --- 4) alles andere loggen ---
            std::cout << CYA << "[server] " << RESET << line << "\n";
        }
    }

    std::cout << GRE << "[init] " << RESET << "Bot loop left.\n";
}

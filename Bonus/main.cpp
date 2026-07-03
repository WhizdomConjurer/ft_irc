/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: reriebsc <reriebsc@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/18 12:37:13 by reriebsc          #+#    #+#             */
/*   Updated: 2025/12/10 15:04:53 by reriebsc         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/bot.hpp"
#include <iostream>
#include <vector>
#include <string>

// ===== Helper: trim (C++98-kompatibel) =====
static inline bool is_space_uc(unsigned char c){ return std::isspace(c) != 0; }

static std::string ltrim(std::string s)
{
    std::string::size_type i = 0;
    while (i < s.size() && is_space_uc((unsigned char)s[i])) ++i;
    return s.substr(i);
}

static std::string rtrim(std::string s)
{
    if (s.empty()) return s;
    std::string::size_type i = s.size() - 1;
    while (i != (std::string::size_type)-1 && is_space_uc((unsigned char)s[i])) {
        if (i == 0) { return std::string(); }
        --i;
    }
    return s.substr(0, i + 1);
}

static std::string trim(std::string s){ return rtrim(ltrim(s)); }

static bool is_digits(const std::string& s)
{
    if (s.empty()) return false;
    for (std::string::size_type i = 0; i < s.size(); ++i)
    {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

static std::string mask_secret(const std::string& s)
{
    if (s.empty()) return "(empty)";
    std::string out; out.reserve(s.size());
    for (std::string::size_type i = 0; i < s.size(); ++i) out.push_back('y');
    return out;
}

static std::string to_lower(std::string s) 
{
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

int parse(std::vector<std::string> &values)
{
    values.clear();

    const char* path = "Bonus/.config";
    std::ifstream file(path);

    if (!file.is_open())
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "Can`t open " << BOLD << path << RESET << " the config File.\n";
        return 1;
    }

    std::cout << BLU << BOLD << "┌─ Load config ───────────────────────────────┐\n" << RESET;
    std::cout << CYA << "• " << RESET << "Pfad: " << BOLD << path << RESET << "\n";

    // Pflicht-Keys
    const char* required_keys[5] = {"ADDRESS","PORT","PASSWORD","NICKNAME","FILE"};

    std::map<std::string, std::string> kv;
    std::string line;
    int lineno = 0;
    int consumed = 0;

    while (std::getline(file, line))
    {
        ++lineno;

        // CR entfernen (falls CRLF)
        if (!line.empty() && line[line.size()-1] == '\r')
            line.erase(line.end()-1);

        std::string raw = trim(line);

        if (raw.empty()) 
            continue;                 // Leerzeilen überspringen
        if (raw[0] == '#' || raw[0] == ';') 
            continue; // Kommentare (# oder ;) überspringen

        std::string::size_type eq = raw.find('=');

        if (eq == std::string::npos)
        {
            std::cerr << YEL << "⚠ Warning: " << RESET
                      << "Line " << lineno << " have no '=' and will be ignored.\n";
            continue;
        }

        std::string key = trim(raw.substr(0, eq));
        std::string val = raw.substr(eq + 1); // Rest (kann '=' enthalten)
        val = trim(val);

        if (key.empty())
        {
            std::cerr << YEL << "⚠ Warning: " << RESET
                      << "Empty Key in Line " << lineno << " will be ignored.\n";
            continue;
        }

        // Duplikate überschreiben zuletzt (explizit anzeigen)
        if (kv.count(key) != 0)
        {
            std::cerr << YEL << "⚠ Note: " << RESET
                      << "Key " << BOLD << key << RESET
                      << " was set bevore – last value will be used.\n";
        }

        kv[key] = val;
        ++consumed;
    }
    file.close();

    if (consumed == 0)
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "NO VALID VALUE IN " << BOLD << path << RESET << ".\n";
        return 1;
    }

    // Pflichtfelder prüfen
    bool ok = true;
    for (int i = 0; i < 5; ++i)
    {
        if (kv.count(required_keys[i]) == 0)
        {
            std::cerr << RED << "✗ Error: " << RESET
                      << "required field " << BOLD << required_keys[i] << RESET << " missing.\n";
            ok = false;
        }
    }

    if (!ok) 
        return 1;

    // Validierungen & hübsche Ausgabe
    std::cout << GRE << "✓ " << RESET << "Config loadet:\n";

    // ADDRESS
    const std::string& address = kv["ADDRESS"];
    std::cout << DIM << "  ADDRESS : " << RESET << (address.empty()? "(empty)" : address) << "\n";

    // PORT
    const std::string& port = kv["PORT"];
    bool port_ok = is_digits(port);
    int port_i = port_ok ? std::atoi(port.c_str()) : -1;
    if (!port_ok || port_i < 1024 || port_i > 65535)
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "PORT musst be nummeric (1024..65535)."
                  << BOLD << port << RESET << "\n";
        return 1;
    }
    std::cout << DIM << "  PORT    : " << RESET << port << "\n";

    // PASSWORD
    const std::string& pass = kv["PASSWORD"];
    if (pass.empty())
    {
        std::cerr << YEL << "⚠ Warning: " << RESET
                  << "PASSWORD ist Empty.\n";
    }
    std::cout << DIM << "  PASSWORD: " << RESET << mask_secret(pass) << "\n";

    // NICKNAME
    const std::string& nick = kv["NICKNAME"];
    if (nick.empty())
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "NICKNAME can`t be empty.\n";
        return 1;
    }
    std::cout << DIM << "  NICK    : " << RESET << nick << "\n";

    // FILE
    const std::string& filev = kv["FILE"];
    if (filev.empty())
    {
        std::cerr << YEL << "⚠ Warning: " << RESET
                  << "FILE is empty – the features can`t be used.\n";
    }
    std::cout << DIM << "  FILE    : " << RESET << (filev.empty()? "(empty)" : filev) << "\n";

    // Unbekannte Keys (nur Info)
    if (kv.size() > 5)
    {
        std::cout << MAG << "• " << RESET << "Unknown keys detected: ";
        bool first = true;
        for (std::map<std::string,std::string>::const_iterator it = kv.begin(); it != kv.end(); ++it)
        {
            if (it->first=="ADDRESS"||it->first=="PORT"||it->first=="PASSWORD"||it->first=="NICKNAME"||it->first=="FILE")
                continue;
            if (!first) 
                std::cout << ", ";
            std::cout << it->first;
            first = false;
        }
        std::cout << "\n";
    }

    // In der vom restlichen Code erwarteten Reihenfolge zurückgeben
    values.push_back(address);
    values.push_back(port);
    values.push_back(pass);
    values.push_back(nick);
    values.push_back(filev);

    std::cout << GRE << BOLD << "✓✓ " << RESET
              << "Parsing Done.\n"
              << BLU << BOLD << "└────────────────────────────────────────────┘" << RESET << "\n";

    return 0;
}

// -----------------------------------------------------------
// Prüft ob Port gültig ist (nur Zahlen & im Bereich 1024–65535)
bool isPortValid(const std::string& port)
{
    // Port darf nur aus Ziffern bestehen
    for (std::string::size_type i = 0; i < port.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(port[i])))
            return false;

    int portNum = std::atoi(port.c_str());
    return (portNum >= 1024 && portNum <= 65535);
}

// -----------------------------------------------------------
// Sendet Nachricht an Socket (mit Statusausgabe)
void sendMessageSafe(int fd, const std::string& msg)
{
    if (msg.empty())
        return;

    ssize_t sent = send(fd, msg.c_str(), msg.size(), 0);
    if (sent == -1)
        std::cerr << RED << "✗ [Send] Fehler beim Senden an Socket " << fd << RESET << std::endl;
    else
        std::cout << GRE << "→ [Send] " << RESET << msg.substr(0, msg.find('\r')) << std::endl;
}

// -----------------------------------------------------------
// Signalbehandlung (z. B. STRG+C)
void handleSignal(int signum)
{
    (void)signum;

    std::cout << std::endl
              << YEL << "⚠ Signal get – end connecktion clearly..." << RESET << std::endl;

    extern int ircsock; // wird außerhalb (z. B. main.cpp) definiert
    sendMessageSafe(ircsock, "QUIT :Bot disconnected\r\n");

    std::exit(0);
}


// ===== globale Socket-ID, damit der Signal-Handler sauber QUIT senden kann =====
int ircsock = -1;

// ===== kleine Helper zum Senden (sendAll + hübsches Logging) =====
static bool sendAll(int fd, const char* data, size_t len) 
{
    size_t sent = 0;
    while (sent < len) 
    {
        ssize_t n = ::send(fd, data + sent, len - sent, 0);
        if (n < 0) 
        {
            if (errno == EINTR) 
                continue;     // von Signal unterbrochen → erneut senden
            if (errno == EAGAIN || errno == EWOULDBLOCK) 
                continue; // kurz warten wäre ideal
            return false;
        }
        sent += static_cast<size_t>(n);
    }
    return true;
}

static bool sendLine(int fd, const std::string& line) 
{
    if (line.empty()) 
        return true;
    if (!sendAll(fd, line.c_str(), line.size())) 
    {
        std::cerr << RED << "✗ [Send] " << RESET
                  << "failed: " << strerror(errno) << "\n";
        return false;
    }
    // hübsch nur bis CR anzeigen
    std::string preview = line;
    std::string::size_type cut = preview.find('\r');
    if (cut != std::string::npos) preview.erase(cut);
    std::cout << GRE << "→ [Send] " << RESET << preview << "\n";
    return true;
}




int main()
{
    Bot bot;

    std::cout << BOLD << BLU
              << "┌──────────────────────────────────────────────────────┐\n"
              << "│ " << RESET << BOLD << "IRC Bot Setup" << BLU
              << "                                         │\n"
              << "└──────────────────────────────────────────────────────┘" << RESET << "\n";

    std::cout << CYA << "ℹ " << RESET
              << "The configuration will be read from " << BOLD << "BONUS/settings" << RESET
              << " You can change the Values there \n";

    std::vector<std::string> av;
    if (parse(av)) 
    {
        std::cerr << RED << "✗ Error: "
                  << RESET << "Cant`t read the correkt Values from settings\n";
        return 1;
    }

    // Erwartete Reihenfolge aus parse(): 
    // av[0]=ADDRESS, av[1]=PORT, av[2]=PASSWORD, av[3]=NICKNAME, av[4]=FILE
    if (av.size() < 5) {
        std::cerr << RED << "✗ Error: " << RESET << "settings: missing fields.\n";
        return 1;
    }

    const std::string& address_raw = av[0];
    const std::string& port_str    = av[1];
    const std::string& password    = av[2];
    const std::string& nickname    = av[3];
    const std::string& filename    = av[4];

    // ——— Validierungen & Status ———
    bool ok = true;

    if (!isPortValid(port_str)) 
    {
        std::cerr << RED << "✗ Invalid port: " << RESET << port_str 
                  << " (expected 1024..65535, digits only)\n";
        ok = false;
    }

    if (password.empty()) 
    {
        std::cerr << YEL << "⚠ Warning: " << RESET << "PASSWORD is empty.\n";
    }

    if (password.size() > 64) 
    {
        std::cerr << YEL << "⚠ Warning: " << RESET 
                  << "PASSWORD length seems unusual (" << password.size() << ").\n";
    }

    if (nickname.empty()) 
    {
        std::cerr << RED << "✗ Invalid nickname: " << RESET << "(empty)\n";
        ok = false;
    }

    if (!filename.empty()) 
    {
        std::ifstream fcheck(filename.c_str());

        if (!fcheck.is_open()) 
        {
            std::cerr << YEL << "⚠ Warning: " << RESET 
                      << "FILE '" << filename << "' not readable — 'nokta' feature may be disabled.\n";
        }
    }
    
    else 
    {
        std::cerr << YEL << "⚠ Warning: " << RESET 
                  << "FILE is empty — 'nokta' feature may be disabled.\n";
    }

    if (!ok) return 1;

    // ——— Signals registrieren ———
    std::signal(SIGINT,  handleSignal);
    std::signal(SIGQUIT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    // ——— Address normalisieren ———
    std::string address = to_lower(address_raw);
    if (address == "localhost")
        address = "127.0.0.1";

    // ——— Bot vorbereiten ———
    bot.setNick(nickname);

    // nokta-Daten optional laden (kein harter Exit, aber Log)
    if (!filename.empty()) 
    {
        if (!bot.getnokat(filename))
            std::cerr << YEL << "⚠ Warning: " << RESET 
                      << "Could not load nokta lines from '" << filename << "'.\n";
    }

    // ——— Übersicht (schön formatiert) ———
    std::cout << GRE << "✓ Config OK" << RESET << "\n"
              << DIM << "  ADDRESS : " << RESET << address << "\n"
              << DIM << "  PORT    : " << RESET << port_str << "\n"
              << DIM << "  NICK    : " << RESET << nickname << "\n"
              << DIM << "  PASS    : " << RESET << mask_secret(password) << "\n"
              << DIM << "  FILE    : " << RESET << (filename.empty()? "(empty)" : filename) << "\n";


    // ===== Socket aufbauen =====
    std::cout << BLU << BOLD << "┌─ Connect to IRC ───────────────────────────┐\n" << RESET;

    struct sockaddr_in ircAddr;
    std::memset(&ircAddr, 0, sizeof(ircAddr));
    ircAddr.sin_family = AF_INET;
    ircAddr.sin_port   = htons(std::atoi(port_str.c_str()));

    // Adresse (IPv4) parsen: zuerst inet_pton, fallback inet_addr
    {
        struct in_addr inaddr;
        if (::inet_pton(AF_INET, address.c_str(), &inaddr) == 1) 
        {
            ircAddr.sin_addr = inaddr;
        } 
        else 
        {
            // fallback: inet_addr (veraltet, aber ok als Reserve)
            unsigned long a = ::inet_addr(address.c_str());
            if (a == INADDR_NONE) 
            {
                std::cerr << RED << "✗ Error: " << RESET
                          << "Invalid IPv4 address: " << address << "\n";
                return 1;
            }
            ircAddr.sin_addr.s_addr = a;
        }
    }

    ircsock = ::socket(AF_INET, SOCK_STREAM, 0);
    if (ircsock == -1) 
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "socket() failed: " << strerror(errno) << "\n";
        return 1;
    }

    std::cout << CYA << "• " << RESET << "Connecting to "
              << BOLD << address << RESET << ":" << BOLD << port_str << RESET << " ...\n";

    if (::connect(ircsock, reinterpret_cast<struct sockaddr*>(&ircAddr), sizeof(ircAddr)) == -1) 
    {
        std::cerr << RED << "✗ Error: " << RESET
                  << "connect() failed: " << strerror(errno) << "\n";
        ::close(ircsock);
        ircsock = -1;
        return 1;
    }

    std::cout << GRE << "✓ " << RESET << "TCP connection established.\n";

    // ===== IRC-Handshake =====
    std::cout << CYA << "• " << RESET << "Performing IRC handshake ...\n";

    // PASS (nur wenn gesetzt)
    if (!password.empty()) 
    {
        if (!sendLine(ircsock, std::string("PASS ") + password + "\r\n")) 
        {
            ::close(ircsock); ircsock = -1; return 1;
        }
    }

    // NICK
    if (!sendLine(ircsock, std::string("NICK ") + nickname + "\r\n")) 
    {
        ::close(ircsock); ircsock = -1; return 1;
    }

    // USER <username> 0 * :<realname>
    {
        std::string userLine = std::string("USER ") + nickname + " 0 * :" + "bot" + "\r\n";
        if (!sendLine(ircsock, userLine)) 
        {
            ::close(ircsock); ircsock = -1; return 1;
        }
    }

    std::cout << GRE << "✓ " << RESET << "Handshake sent. Waiting for welcome ...\n"
              << BLU << BOLD << "└────────────────────────────────────────────┘" << RESET << "\n";

    bot._sendMessage("JOIN #test", ircsock);
    sleep(1);

    //// ===== Übergabe an den Bot (deine Event-Loop) =====
    std::cout << GRE << BOLD << "▶ " << RESET << "Entering bot loop ...\n";
    bot.init(ircsock);
    std::cout << YEL << "■ " << RESET << "Bot loop ended. Closing socket.\n";

    // ===== sauber aufräumen =====
    if (ircsock != -1) 
    {
        ::shutdown(ircsock, SHUT_RDWR);
        ::close(ircsock);
        ircsock = -1;
    }
        // Ab hier: Socket aufbauen, connect(), PASS/NICK/USER senden, bot.init(...)
        // (mache ich im nächsten Schritt)

    return 0;
}
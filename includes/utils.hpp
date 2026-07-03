#include <iostream>
#include <string>

class Server;
class Channel;
class User;
class UserManager;

bool isValidChannelName(std::string name);
bool isValidNickname(std::string name);
void sendNeedMoreParams(User &user, const std::string &cmd);

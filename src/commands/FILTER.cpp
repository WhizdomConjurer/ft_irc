#include"commands.hpp"
#include"networking.hpp"

extern std::list<std::string> outputFilter;

void commands::FILTER(User& user, std::list<std::string> arguments) {
	std::list<std::string>::iterator currentArgument = arguments.begin();
	while(currentArgument != arguments.end()) {
		if(currentArgument -> at(0) != '+' && currentArgument -> at(0) != '-') {
			std::cout << "\e[1;33m>> Unable to set new filter\e[0;0m" << std::endl;
			return;
		}
		currentArgument++;
	}
	outputFilter = arguments;
	(void)user;
}
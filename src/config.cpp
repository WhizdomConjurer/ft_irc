#include"config.hpp"
#include<iostream>
#include<cassert>

namespace config {
	enum {
		TOKEN_GENERIC,
		TOKEN_SEPARATOR,
		TOKEN_OPEN_BRACKET,
		TOKEN_CLOSE_BRACKET,
		TOKEN_OPEN_QUOTE,
		TOKEN_CLOSE_QUOTE,
		TOKEN_MAX
	};

	static void errorToken(char token) {
		assert(token != TOKEN_GENERIC);
		switch(token) {
			case TOKEN_SEPARATOR:
				std::cerr << "separator";
				break;
			case TOKEN_OPEN_BRACKET:
				std::cerr << "open bracket";
				break;
			case TOKEN_CLOSE_BRACKET:
				std::cerr << "close bracket";
				break;
			case TOKEN_OPEN_QUOTE:
				std::cerr << "open quote";
				break;
			case TOKEN_CLOSE_QUOTE:
				std::cerr << "close quote";
				break;
			default:
				std::cerr << token;
				break;
		}
	}

	bool analyzeAndTokenize(std::string& configString) {
		std::string::iterator configIterator = configString.begin();
		int line = 1;
		int openSince = 0;
		int bracketLevel = 0;
		char previous = '\0';
		bool isEscaped = false;
		bool isInQuotes = false;
		while(configIterator != configString.end()) {
			if(*configIterator < TOKEN_MAX) {
				std::cerr << "Invalid token " << static_cast<int>(*configIterator) << " on line " << line << std::endl;
				return false;
			}
			if(*configIterator == '\n')
				line++;
			if(!isEscaped && (!isInQuotes || *configIterator == '"')) {
				switch(*configIterator) {
					case ':':
					case ',':
						*configIterator = TOKEN_SEPARATOR;
						break;
					case '[':
						*configIterator = TOKEN_OPEN_BRACKET;
						bracketLevel++;
						break;
					case ']':
						*configIterator = TOKEN_CLOSE_BRACKET;
						bracketLevel--;
						break;
					case '"':
						if(isInQuotes)
							*configIterator = TOKEN_CLOSE_QUOTE;
						else
							*configIterator = TOKEN_OPEN_QUOTE;
						openSince = line;
						isInQuotes = !isInQuotes;
						break;
					case '\\':
						isEscaped = true;
						[[fallthrough]];
					case ' ':
					case '\t':
					case '\n':
						configIterator = configString.erase(configIterator);
						continue;
				}
				uint8_t prepends[TOKEN_MAX] = {
					// [TOKEN_GENERIC]			= 0b111010,
					// [TOKEN_SEPARATOR]		= 0b100101,
					// [TOKEN_OPEN_BRACKET]	= 0b011000,
					// [TOKEN_CLOSE_BRACKET]	= 0b100101,
					// [TOKEN_OPEN_QUOTE]		= 0b011000,
					// [TOKEN_CLOSE_QUOTE]		= 0b100111
				};
				prepends[TOKEN_GENERIC]			= 0b111010;
				prepends[TOKEN_SEPARATOR]		= 0b100101;
				prepends[TOKEN_OPEN_BRACKET]	= 0b011000;
				prepends[TOKEN_CLOSE_BRACKET]	= 0b100101;
				prepends[TOKEN_OPEN_QUOTE]		= 0b011000;
				prepends[TOKEN_CLOSE_QUOTE]		= 0b100111;

				if(previous == '\0')
					previous = TOKEN_SEPARATOR;
				{
					int currentToken = *configIterator;
					if(currentToken >= TOKEN_MAX)
						currentToken = TOKEN_GENERIC;
					int previousToken = previous;
					if(previousToken >= TOKEN_MAX)
						previousToken = TOKEN_GENERIC;
					if(!(prepends[currentToken] & (0b100000 >> previousToken))) {
						std::cerr << "Unexpected ";
						errorToken(*configIterator);
						std::cerr << " after ";
						errorToken(previous);
						std::cerr << " on line " << line << std::endl;
						return false;
					}
				}
			} else {
				isEscaped = false;
			}
			previous = *configIterator;
			configIterator++;
		}
		if(isInQuotes)
			std::cerr << "Unclosed quotes on line " << openSince << std::endl;
		if(bracketLevel != 0)
			std::cerr << "Invalid bracket level of " << bracketLevel << std::endl;
		return !isInQuotes && bracketLevel == 0;
	}

	list_t* parse(std::string configString) {
		list_t* configList = new list_t;
		std::string::iterator configIterator = configString.begin();
		//std::cout << configString << std::endl;
		while(configIterator != configString.end()) {
			node_t node = {
				.list = NULL,
				.string = std::string()
			};
			if(*configIterator == TOKEN_OPEN_BRACKET) {
				configIterator++;
				std::string::iterator subIterator = configIterator;
				int bracketLevel = 1;
				while(true) {
					bracketLevel += (*configIterator == TOKEN_OPEN_BRACKET);
					bracketLevel -= (*configIterator == TOKEN_CLOSE_BRACKET);
					if(bracketLevel == 0)
						break;
					configIterator++;
					assert(configIterator != configString.end());
				}
				// Preparing node sublist
				node.list = parse(std::string(subIterator, configIterator));
			} else {
				char searchedToken = TOKEN_SEPARATOR;
				if(*configIterator == TOKEN_OPEN_QUOTE) {
					configIterator++;
					searchedToken = TOKEN_CLOSE_QUOTE;
				}
				//std::cout << *configIterator;
				std::string::iterator startIterator = configIterator;
				while(configIterator != configString.end() && *configIterator != searchedToken) {
					configIterator++;
				}
				// Preparing node substring
				node.string = std::string(startIterator, configIterator);
				if(configIterator != configString.end())
					configIterator++;
			}
			//assert(configIterator != configString.end());
			configList -> push_back(node);
		}
		return configList;
	}

	static void printIndented(std::string string, int indentation) {
		while(indentation > 0) {
			std::cout << '\t';
			indentation--;
		}
		std::cout << string << std::endl;
	}

	void printList(list_t* list, int indentation) {
		if(list -> front().string == "NO_PRINT")
			return;
		list_t::iterator configIterator = list -> begin();
		while(configIterator != list -> end()) {
			if(configIterator -> list == NULL) {
				printIndented(configIterator -> string, indentation);
			} else {
				printIndented("list [", indentation);
				printList(configIterator -> list, indentation + 1);
				printIndented("] endlist", indentation);
			}
			configIterator++;
		}
	}

	void deleteList(list_t* list) {
		if(list == NULL)
			return;
		list_t::iterator configIterator = list -> begin();
		while(configIterator != list -> end()) {
			if(configIterator -> list != NULL)
				deleteList(configIterator -> list);
			configIterator++;
		}
		delete list;
	}

	const node_t* getNodeById(const list_t* list, std::string id) {
		assert(list != NULL);
		size_t nextDot = id.find('.');
		std::string name = id.substr(0, nextDot);
		id.erase(0, nextDot);
		if(!id.empty())
			id.erase(1);
		list_t::const_iterator configIterator = list -> begin();
		while(configIterator != list -> end()) {
			if(configIterator -> list == NULL) {
				if(configIterator -> string == name && id.empty())
					return &*configIterator;
			} else {
				node_t firstNode = configIterator -> list -> front();
				if(firstNode.list == NULL && firstNode.string == name) {
					if(id.empty())
						return &*configIterator;
					else
						return getNodeById((const config::list_t*)configIterator -> list, id);
				}
			}
			configIterator++;
		}
		return NULL;
	}

	const std::string* getValueById(const list_t* list, std::string id) {
		const node_t* node = getNodeById(list, id);
		if(node == NULL)
			return NULL;
		list_t* nodeList = node -> list;
		if(nodeList == NULL)
			return NULL;
		list_t::iterator nodeListIterator = nodeList -> begin();
		nodeListIterator++;
		if(nodeListIterator == nodeList -> end())
			return NULL;
		return &nodeListIterator -> string;
	}
};

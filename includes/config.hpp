#ifndef CONFIG_HPP
	#define CONFIG_HPP
	#include<list>
	#include<string>

namespace config {
	typedef struct node_s {
		std::list<struct node_s>* list;
		std::string string;
	} node_t;

	typedef struct std::list<node_t> list_t;

	bool analyzeAndTokenize(std::string& configString);
	list_t* parse(std::string configString);
	void printList(list_t* list, int indentation);
	void deleteList(list_t* list);
	const node_t* getNodeById(const list_t* list, std::string id);
	const std::string* getValueById(const list_t* list, std::string id);
};

#endif

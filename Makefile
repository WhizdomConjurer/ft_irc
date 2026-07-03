CXX         := clang++
CXXFLAGS    := -Wall -Wextra -Werror -std=c++17 -g
IFLAGS      := -Iincludes

SRC_DIR     := src
OBJ_DIR     := obj

BONUS_DIR   := Bonus
OBJ_BONUS   := obj_bonus
SRCS	:= 	$(SRC_DIR)/commands.cpp\
			$(SRC_DIR)/utils.cpp\
			$(SRC_DIR)/Server.cpp\
			$(SRC_DIR)/User.cpp\
			$(SRC_DIR)/Channel.cpp\
			$(SRC_DIR)/networking.cpp\
			$(SRC_DIR)/config.cpp\
			$(SRC_DIR)/commands/PASS.cpp\
			$(SRC_DIR)/commands/NICK.cpp\
			$(SRC_DIR)/commands/USER.cpp\
			$(SRC_DIR)/commands/QUIT.cpp\
			$(SRC_DIR)/commands/JOIN.cpp\
			$(SRC_DIR)/commands/PART.cpp\
			$(SRC_DIR)/commands/LIST.cpp\
			$(SRC_DIR)/commands/VERSION.cpp\
			$(SRC_DIR)/commands/PRIVMSG.cpp\
			$(SRC_DIR)/commands/WHO.cpp\
			$(SRC_DIR)/commands/WHOIS.cpp\
			$(SRC_DIR)/commands/MODE.cpp\
			$(SRC_DIR)/commands/KICK.cpp\
			$(SRC_DIR)/commands/INVITE.cpp\
			$(SRC_DIR)/commands/PING.cpp\
			$(SRC_DIR)/commands/NAMES.cpp\
			$(SRC_DIR)/commands/LINKS.cpp\
			$(SRC_DIR)/commands/TIME.cpp\
			$(SRC_DIR)/commands/INFO.cpp\
			$(SRC_DIR)/commands/NOTICE.cpp\
			$(SRC_DIR)/commands/KILL.cpp\
			$(SRC_DIR)/commands/OPER.cpp\
			$(SRC_DIR)/commands/AWAY.cpp\
			$(SRC_DIR)/commands/TOPIC.cpp\
			$(SRC_DIR)/commands/ADMIN.cpp\
			$(SRC_DIR)/commands/TRACE.cpp\
			$(SRC_DIR)/commands/SUMMON.cpp\
			$(SRC_DIR)/commands/WALLOPS.cpp\
			$(SRC_DIR)/commands/USERHOST.cpp\
			$(SRC_DIR)/commands/ISON.cpp\
			$(SRC_DIR)/commands/FILTER.cpp\
			$(SRC_DIR)/commands/STATS.cpp\
			$(SRC_DIR)/commands/REHASH.cpp\
# 			$(SRC_DIR)/fileTransfer.cpp\
#  			$(SRC_DIR)/commands/WHOWAS.cpp\

# Zu jeder src/..cpp gehört ein obj/..o
OBJS        := $(SRCS:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)

# -------------------------
# Quellen Bot (Bonus)
# -------------------------
BONUS_SRCS      := $(BONUS_DIR)/main.cpp \
                   $(BONUS_DIR)/player.cpp \
                   $(BONUS_DIR)/bot.cpp

# Wir tragen hier JEDES .o EXPLIZIT ein.
BONUS_OBJS      := $(OBJ_BONUS)/main.o \
                   $(OBJ_BONUS)/player.o \
                   $(OBJ_BONUS)/bot.o

# -------------------------
# Targets
# -------------------------
NAME        := ircserv
NAME_BONUS  := bot

all: $(NAME)

bonus: $(NAME_BONUS)

# -------------------------
# Build-Regeln Hauptserver
# -------------------------
# generische Regel: src/...cpp -> obj/...o
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(OBJ_DIR)/commands
	@$(CXX) $(CXXFLAGS) $(IFLAGS) -c $< -o $@

# Link Hauptserver
$(NAME): $(OBJS)
	@$(CXX) $(CXXFLAGS) $(OBJS) -fsanitize=address,undefined -o $(NAME)
	@echo "$(NAME) is compiled!"

# -------------------------
# Build-Regeln Bonus (EXPLIZIT, KEINE PATTERN MAGIC)
# -------------------------
# main.o
$(OBJ_BONUS)/main.o: $(BONUS_DIR)/main.cpp
	@mkdir -p $(OBJ_BONUS)
	@$(CXX) $(CXXFLAGS) $(IFLAGS) -c $< -o $@

# player.o
$(OBJ_BONUS)/player.o: $(BONUS_DIR)/player.cpp
	@mkdir -p $(OBJ_BONUS)
	@$(CXX) $(CXXFLAGS) $(IFLAGS) -c $< -o $@

# bot.o
$(OBJ_BONUS)/bot.o: $(BONUS_DIR)/bot.cpp
	@mkdir -p $(OBJ_BONUS)
	@$(CXX) $(CXXFLAGS) $(IFLAGS) -c $< -o $@

# Link Bot
$(NAME_BONUS): $(BONUS_OBJS)
	@$(CXX) $(CXXFLAGS) $(BONUS_OBJS) -fsanitize=address -o $(NAME_BONUS)
	@echo "$(NAME_BONUS) is compiled!"

# -------------------------
# Cleaning
# -------------------------
clean:
	rm -rf $(OBJ_DIR) $(OBJ_BONUS)

fclean: clean
	rm -f $(NAME) $(NAME_BONUS)

re: fclean all

.PHONY: all bonus re clean fclean

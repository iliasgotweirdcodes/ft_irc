
NAME = ircserv
BONUS_NAME = quizbot

CPP = c++
CPPFLAGS = -Wall -Wextra -Werror -std=c++98

INCLUDES = -Iincludes -Ibonus

SRCS = main.cpp server/server.cpp client/client.cpp channel/channel.cpp \
cmds/invite.cpp cmds/kick.cpp cmds/privmsg.cpp cmds/topic.cpp cmds/join.cpp cmds/mode.cpp

OBJS = $(SRCS:.cpp=.o)

BONUS_SRCS = bonus/main_bonus.cpp bonus/QuizBot.cpp

BONUS_OBJS = $(BONUS_SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJS)
	$(CPP) $(CPPFLAGS) $(OBJS) -o $(NAME)

bonus: $(BONUS_NAME)

$(BONUS_NAME): $(BONUS_OBJS)
	$(CPP) $(CPPFLAGS) $(BONUS_OBJS) -o $(BONUS_NAME)

%.o: %.cpp includes/channel.hpp includes/client.hpp includes/replies.hpp includes/server.hpp Bonus/QuizBot.hpp
	$(CPP) $(CPPFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(BONUS_OBJS)

fclean: clean
	rm -f $(NAME) $(BONUS_NAME)

re: fclean all

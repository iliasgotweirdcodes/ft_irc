NAME = ircserv

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

SRCS =  \
main.cpp \
server/server.cpp \
client/client.cpp \
server/proccessmessage.cpp \
channel/channel.cpp \
cmds/invite.cpp cmds/kick.cpp cmds/privmsg.cpp cmds/topic.cpp cmds/join.cpp cmds/mode.cpp

OBJS = $(SRCS:.cpp=.o)

INCLUDES = -Iincludes

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
#include <iostream>
#include <cstdlib>
#include "QuizBot.hpp"


int main(int ac, char** av)
{
    if (ac != 4)
    {
        std::cerr << "Usage: " << av[0] << " <host> <port> <password>\n" << "Example: " << av[0] << " 127.0.0.1 6666 p" << std::endl;
        return 1;
    }

    std::string host = av[1];
    int port = std::atoi(av[2]);
    std::string pass = av[3];

    if (port <= 0 || port > 65535)
    {
        std::cerr << "Error: invalid port" << std::endl;
        return 1;
    }

    QuizBot bot(host, port, pass);
    bot.run();
    return 0;
} 
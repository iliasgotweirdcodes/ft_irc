#include "includes/server.hpp"
#include <iostream>

void f()
{
    system("leaks ircserver");
}

int main(int argc, char **argv)
{
    atexit(f);
    if (argc != 3)
    {
        std::cerr << "Usage: ./ircserv <port> <password>" << std::endl;
        return 1;
    }

    int port = std::atoi(argv[1]);
    std::string password = argv[2];

    if (port <= 0 || port > 65535)
    {
        std::cerr << "Error: invalid port" << std::endl;
        return 1;
    }
    if (argv[2][0] == '\0')
    {
        std::cout << "Error : empty password " << std::endl;
        return -1;
    }


    Server server(port, password);

    try
    {
        server.init();
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
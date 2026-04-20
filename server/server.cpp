#include "../includes/server.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"
// #include <iostream>
// #include <poll.h>
// #include <vector>
// #include <unistd.h>
// #include <cstring>
// #include <arpa/inet.h>
// #include <sys/socket.h>

Server::Server(int port, const std::string& password)
{
    this->password = password;
    this->port = port;
}

Server::~Server() {}

void Server::init()
{
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0)
    {
        std::cerr << "socket error\n";
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in serverAddr;
    std::memset(&serverAddr, 0, sizeof(serverAddr));

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0)
    {
        std::cerr << "bind failed\n";
        exit(EXIT_FAILURE);
    }

    if (listen(serverSocket, 10) < 0)
    {
        std::cerr << "listen failed\n";
        exit(EXIT_FAILURE);
    }

    std::cout << "Server started\n";
}

int Server::acceptClient()
{
    sockaddr_in clientAddr;
    socklen_t len = sizeof(clientAddr);

    int fd = accept(serverSocket, (sockaddr*)&clientAddr, &len);
    if (fd < 0)
    {
        std::cerr << "accept failed\n";
        return -1;
    }

    clients[fd] = new Client(fd);

    std::cout << "Client connected fd=" << fd << "\n";
    return fd;
}

void Server::removeClient(int fd)
{
    std::map<int, Client*>::iterator it = clients.find(fd);

    if (it != clients.end())
    {
        delete it->second;
        clients.erase(it);
    }

    close(fd);

    for (std::vector<pollfd>::iterator it2 = fds.begin(); it2 != fds.end(); )
    {
        if (it2->fd == fd)
            it2 = fds.erase(it2);
        else
            ++it2;
    }

    std::cout << "Client removed fd=" << fd << "\n";
}

// ---------------- RUN LOOP ----------------

void Server::run()
{
    fds.clear();

    pollfd serverPoll;
    serverPoll.fd = serverSocket;
    serverPoll.events = POLLIN;
    fds.push_back(serverPoll);

    while (true)
    {
        if (poll(&fds[0], fds.size(), -1) < 0)
        {
            std::cerr << "poll failed\n";
            return;
        }

        for (size_t i = 0; i < fds.size(); i++)
        {
            // handle disconnect/error
            if (fds[i].revents & (POLLHUP | POLLERR))
            {
                removeClient(fds[i].fd);
                continue;
            }

            if (fds[i].fd == serverSocket && (fds[i].revents & POLLIN))
            {
                int newFd = acceptClient();
                if (newFd >= 0)
                {
                    pollfd p;
                    p.fd = newFd;
                    p.events = POLLIN;
                    fds.push_back(p);
                }
            }
            else if (fds[i].revents & POLLIN)
            {
                handleClientMessage(fds[i].fd);
            }
        }
    }
}

// ---------------- HANDLE MESSAGE ----------------

// std::string& buf = client->getReadBuf();

//     while (true)
//     {
//         size_t pos = buf.find("\r\n");
//         if (pos == std::string::npos)
//         {
//             // Also handle bare \n clients
//             pos = buf.find('\n');
//             if (pos == std::string::npos)
//                 break;
//         }
//         std::string line = buf.substr(0, pos);
//         buf.erase(0, pos + (buf[pos] == '\r' ? 2 : 1));

//         if (!line.empty())
//             _parseAndDispatch(client, line);

//         // Client might have been removed (QUIT)
//         if (_clients.find(client->getFd()) == _clients.end())
//             return;
//     }



void Server::handleClientMessage(int fd)
{
    char buffer[600];
    int bytes = recv(fd, buffer, sizeof(buffer) - 1, 0);

    if (bytes <= 0)
    {
        std::cout << "Client disconnected fd=" << fd << "\n";
        removeClient(fd);
        return;
    }

    buffer[bytes] = '\0';

    Client* client = getClient(fd);
    if (!client)
        return;

    client->appendBuffer(std::string(buffer));
    process_message(client);
}

// ---------------- GET CLIENT ----------------

Client* Server::getClient(int fd)
{
    std::map<int, Client*>::iterator it = clients.find(fd);

    if (it == clients.end())
        return NULL;

    return it->second;
}

void Server::sendReply(Client& client, const std::string& msg)
{
    send(client.getFd(), msg.c_str(), msg.size(), 0);
}

void Server::tryRegister(Client& client)
{
    if (client.getPassReceived()
        && !client.getNickname().empty()
        && !client.getUsername().empty()
        && !client.getRegistered())
    {
        client.setRegistred(true);

        std::string nick;

        if (client.getNickname().empty())
            nick = UNREGISTERED_NICK;
        else
            nick = client.getNickname();

        sendReply(client, RPL_WELCOME(nick));
        sendReply(client, RPL_YOURHOST(nick, "ircserv", "1.0"));
        sendReply(client, RPL_CREATED(nick, "today"));
        sendReply(client, RPL_MYINFO(nick, "ircserv", "1.0", "i", "itkol"));
    }
}

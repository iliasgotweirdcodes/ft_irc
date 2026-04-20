#include "../includes/server.hpp"
#include "../includes/client.hpp"
#include "../includes/channel.hpp"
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

Server::~Server() 
{
    for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); it++)
        delete it->second;
    _channels.clear();

    // also delete clients, close sockets, etc. (your existing cleanup)
}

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
    // 1) Remove client from all channels FIRST (because channels store Client*)
    for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); )
    {
        Channel* ch = it->second;
        if (ch)
            ch->removeClient(fd);

        // delete channel if empty
        if (ch && ch->isEmpty())
        {
            delete ch;
            std::map<std::string, Channel*>::iterator toErase = it++;
            _channels.erase(toErase);
        }
        else
            it++;
    }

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

void Server::handleClientMessage(int fd)
{
    char buffer[1024];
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

    std::string msg;
    while (!(msg = client->extractMessage()).empty())
    {
        std::cout << "[" << fd << "] " << msg << "\n";
    }
}

// ---------------- GET CLIENT ----------------

Client* Server::getClient(int fd)
{
    std::map<int, Client*>::iterator it = clients.find(fd);

    if (it == clients.end())
        return NULL;

    return it->second;
}

// 1) getChannel: returns NULL if not found
Channel* Server::getChannel(const std::string& name)
{
    std::map<std::string, Channel*>::iterator it = _channels.find(name);
    if (it == _channels.end())
        return NULL;
    return it->second;
}

// 2) getOrCreateChannel: creates if missing
Channel* Server::getOrCreateChannel(const std::string& name)
{
    Channel* ch = getChannel(name);
    if (ch)
        return ch;

    ch = new Channel(name);
    _channels[name] = ch;
    return ch;
}

// 3) removeChannelIfEmpty: delete channel object if no members
void Server::removeChannelIfEmpty(const std::string& name)
{
    std::map<std::string, Channel*>::iterator it = _channels.find(name);
    if (it == _channels.end())
        return;

    if (it->second && it->second->isEmpty())
    {
        delete it->second;
        _channels.erase(it);
    }
}

std::string Server::safeNick(Client* c) const
{
    if (!c || c->getNickname().empty())
        return "*";
    return c->getNickname();
}

std::string Server::makePrefix(Client* c) const
{
    return CLIENT_PREFIX(c->getNickname(), c->getUsername(), "localhost");
}

Client* Server::getClientByNick(const std::string& nick)
{
    for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
    {
        Client* c = it->second;
        if (c && c->getNickname() == nick)
            return c;
    }
    return NULL;
}
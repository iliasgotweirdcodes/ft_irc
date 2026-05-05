#include "../includes/server.hpp"
#include "../includes/client.hpp"
#include "../includes/channel.hpp"
#include "../includes/replies.hpp"

#include <signal.h>
#include <unistd.h>
#include <cstring>

// ---------------- SAFE GLOBAL EXIT ----------------
static bool g_running = true;

static void signalHandler(int)
{
    g_running = false;
}

Server::Server(int port, const std::string& password)
{
    this->password = password;
    this->port = port;
    serverSocket = -1;
}

Server::~Server()
{
    for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); it++)
        delete it->second;
    _channels.clear();

    for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
    {
        close(it->first);
        delete it->second;
    }
    clients.clear();

    if (serverSocket >= 0)
        close(serverSocket);
}

void Server::init()
{
    signal(SIGINT, signalHandler);
    signal(SIGQUIT, signalHandler);
    signal(SIGPIPE, SIG_IGN);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0)
    {
        throw std::runtime_error("socket error");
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
        throw std::runtime_error("bind failed");
    }

    if (listen(serverSocket, 10) < 0)
    {
        throw std::runtime_error("listen failed");
    }

    std::cout << "Server started\n";
}

// int Server::get_port(void)
// {
//     return (this->port);
// }


std::string Server::get_ip_add(void)
{
    sockaddr_in clientAddr = {};
    char ipbuf[INET_ADDRSTRLEN];
    const char* res = inet_ntop(AF_INET, &clientAddr.sin_addr, ipbuf, sizeof(ipbuf));

    std::string ip;
    if (res)
        ip = ipbuf;
    else
        ip = "unknown";

    return (ip);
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
    char ipbuf[INET_ADDRSTRLEN];
    const char* res = inet_ntop(AF_INET, &clientAddr.sin_addr, ipbuf, sizeof(ipbuf));

    std::string ip;
    if (res)
        ip = ipbuf;
    else
        ip = "unknown";

    Client* cl = new Client(fd);
    if (!cl)
    {
        throw std::runtime_error("error allocation");
    }
    cl->setHost(ip);
    clients[fd] = cl;

    std::cout << "Client connected fd=" << fd << "\n";
    return fd;
}

void Server::removeClient(int fd)
{
    for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); )
    {
        Channel* ch = it->second;
        if (ch)
            ch->removeClient(fd);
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

void Server::run()
{
    fds.clear();

    pollfd serverPoll;
    serverPoll.fd = serverSocket;
    serverPoll.events = POLLIN;
    fds.push_back(serverPoll);

    while (g_running)
    {
        if (fds.empty())
            continue;

        if (poll(&fds[0], fds.size(), -1) < 0)
            continue;

        for (size_t i = 0; i < fds.size(); i++)
        {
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

    std::cout << "Server shutting down...\n";
}

void Server::handleClientMessage(int fd)
{
    char buffer[512];
    int bytes = recv(fd, buffer, sizeof(buffer) - 1, 0);

    if (bytes <= 0)
    {
        removeClient(fd);
        return;
    }

    buffer[bytes] = '\0';

    Client* client = getClient(fd);
    if (!client)
        return;

    for (int i = 0; i < bytes; ++i)
    {
        unsigned char c = (unsigned char)buffer[i];
        if (c != '\r' && c != '\n' && c != '\t' && c < 32 && c != 0)
        {
            removeClient(fd);
            return;
        }
    }
    
    client->appendBuffer(std::string(buffer));
    process_message(client);
}

Client* Server::getClient(int fd)
{
    std::map<int, Client*>::iterator it = clients.find(fd);

    if (it == clients.end())
        return NULL;

    return it->second;
}

void Server::sendReply(Client& client, const std::string& msg)
{
    if (send(client.getFd(), msg.c_str(), msg.size(), 0) < 0)
    {
        std::cerr << "send failed" << std::endl;
    }
}

void Server::tryRegister(Client& client)
{
    if (client.getPassReceived()
        && !client.getNickname().empty()
        && !client.getUsername().empty())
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

Channel* Server::getChannel(const std::string& name)
{
    std::map<std::string, Channel*>::iterator it = _channels.find(name);
    if (it == _channels.end())
        return NULL;
    return it->second;
}

Channel* Server::getOrCreateChannel(const std::string& name)
{
    Channel* ch = getChannel(name);
    if (ch)
        return ch;

    ch = new Channel(name);
    if (!ch)
        throw std::runtime_error("bad allocation");
    _channels[name] = ch;
    return ch;
}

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
        return UNREGISTERED_NICK;
    return c->getNickname();
}

std::string Server::makePrefix(Client* c) const
{
    return CLIENT_PREFIX(c->getNickname(), c->getUsername(), c->getHost());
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

bool Server::nicknameExists(const std::string& nick)
{
    for (std::map<int, Client*>::iterator it = clients.begin(); it != clients.end(); ++it)
    {
        if (it->second->getNickname() == nick)
            return true;
    }
    return false;
}




void Server::process_message(Client *client)
{
    std::string &buf = client->get_buffer();

    while (true)
    {
        size_t pos = buf.find("\r\n");
        size_t eraseLen = 0;

        if (pos != std::string::npos)
            eraseLen = 2;
        else
        {
            pos = buf.find('\n');
            if (pos == std::string::npos)
                break;
            eraseLen = 1;
        }

        std::string line = buf.substr(0, pos);
        buf.erase(0, pos + eraseLen);

        if (!line.empty())
            parseAndexec(client, line);

        if (clients.find(client->getFd()) == clients.end())
            return;
    }
}

void Server::parseAndexec(Client* client, const std::string& line)
{
    std::string cmd;
    std::vector<std::string> params;

    std::string rest = line;

    if (!rest.empty() && rest[0] == ':')
    {
        size_t sp = rest.find(' ');
        if (sp == std::string::npos)
            return;
        rest = rest.substr(sp + 1);
    }

    {
        size_t sp = rest.find(' ');
        if (sp == std::string::npos)
        {
            cmd = rest;
            rest.clear();
        }
        else
        {
            cmd = rest.substr(0, sp);
            rest = rest.substr(sp + 1);
        }
    }

    for (size_t i = 0; i < cmd.size(); ++i)
        cmd[i] = std::toupper((unsigned char)cmd[i]);

    while (!rest.empty())
    {
        if (rest[0] == ':')
        {
            params.push_back(rest.substr(1));
            break;
        }
        size_t sp = rest.find(' ');
        if (sp == std::string::npos)
        {
            params.push_back(rest);
            break;
        }
        params.push_back(rest.substr(0, sp));
        rest = rest.substr(sp + 1);
        while (!rest.empty() && rest[0] == ' ')
            rest.erase(0, 1);
    }

    std::cout << "[Recv fd=" << client->getFd() << "] " << cmd;
    for (size_t i = 0; i < params.size(); ++i)
        std::cout << " " << params[i];
    std::cout << std::endl;

    if (cmd == "PING")
    {
        std::string nick;

        if (client->getNickname().empty())
            nick = UNREGISTERED_NICK;
        else
            nick = client->getNickname();

        if (params.size() < 1)
        {
            sendReply(*client, ERR_NOORIGIN(nick));
            return;
        }

        sendReply(*client, RPL_PONG("ircserv", params[0]));
        return;
    }
    if (!client->getRegistered())
    {
        clientAuthentication(client, cmd, params);
        return;
    }
    if (client->getRegistered() == true)
    {
        handlecmds(client, cmd, params);
    }
}

void Server::clientAuthentication(Client *client, const std::string &cmd, const std::vector<std::string> &params)
{
    std::string nick;

    if (client->getNickname().empty())
        nick = UNREGISTERED_NICK;
    else
        nick = client->getNickname();

    if (cmd == "PASS")
    {
        if (client->getPassReceived())
        {
            sendReply(*client, ERR_ALREADYREGISTRED(nick));
            return;
        }

        if (params.size() < 1)
        {
            sendReply(*client, ERR_NEEDMOREPARAMS(nick, "PASS"));
            return;
        }

        if (params[0] == this->password)
            client->setPassReceived(true);
        else
        {
            sendReply(*client, ERR_PASSWDMISMATCH(nick));
            return;
        }
    }
    else if (cmd == "NICK")
    {
        handle_nick(client, params);
    }
    else if (cmd == "USER")
    {
        if (client->getPassReceived() != true)
        {
            sendReply(*client, ERR_NOTREGISTERED());
            return;
        }
        if (client->getRegistered())
        {
            sendReply(*client, ERR_ALREADYREGISTRED(nick));
            return;
        }

        if (params.size() < 4)
        {
            sendReply(*client, ERR_NEEDMOREPARAMS(nick, "USER"));
            return;
        }
        client->setUsername(params[0]);
        client->setHostname(params[1]);
        client->setServername(params[2]);
        client->setRealname(params[3]);
        tryRegister(*client);
    }
    else
    {
        sendReply(*client, ERR_NOTREGISTERED());
    }
}

// void Server::handle_nick(Client *client, const std::vector<std::string> &params)
// {
//     std::string nick;

//     if (client->getNickname().empty())
//         nick = UNREGISTERED_NICK;
//     else
//         nick = client->getNickname();
//      if (client->getPassReceived() != true)
//     {
//         sendReply(*client, ERR_NOTREGISTERED());
//         return;
//     }
//     if (params.size() < 1)
//     {
//         sendReply(*client, ERR_NONICKNAMEGIVEN(nick));
//         return;
//     }
//     client->setNickname(params[0]);
//     tryRegister(*client);
//     if (client->getRegistered() == true)
//     {
//         for (std::map<int ,Client*>::iterator it = clients.begin(); it != clients.end(); it++)
//         {
//             if (Channel::isClientInChannel((*it)->))
//         }
//     }
// }

void Server::handle_nick(Client *client, const std::vector<std::string> &params)
{
    std::string nick;

    if (client->getNickname().empty())
        nick = UNREGISTERED_NICK;
    else
        nick = client->getNickname();

    if (!client->getPassReceived())
    {
        sendReply(*client, ERR_NOTREGISTERED());
        return;
    }

    if (params.size() < 1)
    {
        sendReply(*client, ERR_NONICKNAMEGIVEN(nick));
        return;
    }

    std::string oldNick = client->getNickname();
    std::string newNick = params[0];

    if (nicknameExists(newNick))
    {
        sendReply(*client, ERR_NICKNAMEINUSE(nick, newNick));
        return;
    }

    client->setNickname(newNick);
    if (!client->getRegistered())
        tryRegister(*client);

    if (!oldNick.empty())
    {
        std::string prefix = oldNick + "!" + client->getUsername() + "@" + client->getHost();
        std::string msg = RPL_NICK(prefix, newNick);
        for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); ++it)
        {
            Channel *chan = it->second;

            if (chan->isClientInChannel(client->getFd()))
            {
                chan->broadcast(msg, client->getFd());
            }
        }
    }
}

void Server::handlecmds(Client *client,const std::string& cmd, const std::vector<std::string>& params)
{
    // if (cmd == "QUIT")
    //     handleQuit(client, params);
    if (cmd == "NICK")
        handle_nick(client, params);
    else if (cmd == "KICK")
        cmdKICK(client, params);
    else if (cmd == "INVITE")
        cmdINVITE(client, params);
    else if (cmd == "TOPIC")
        cmdTOPIC(client, params);
    else if (cmd == "PRIVMSG")
    {
        // if (params.size() < 2)
        //     return;

        // std::string channel = params[0];
        // std::string msg = params[1];

        // // 👉 Call bot on EVERY message
        // std::string response;
        // _quizbot.run();
        // if (msg == "quiz")
        //     response = _quizbot.startQuiz();
        // else
        //     response = _quizbot.checkAnswer(client->getNickname(), msg);

        // // 👉 If bot has something to say → send it
        // if (!response.empty())
        // {
        //     Channel* ch = getChannel(channel);
        //     if (ch)
        //         ch->broadcast("QuizBot: " + response, -1);
        // }
        cmdPRIVMSG(client, params);
    }
    else if (cmd == "JOIN")
        cmdJOIN(client, params);
    else if (cmd == "MODE")
        cmdMODE(client, params);
    else
    { 
        std::string nick;

        if (client->getNickname().empty())
            nick = UNREGISTERED_NICK;
        else
            nick = client->getNickname();

        sendReply(*client, ERR_UNKNOWNCOMMAND(nick, cmd));
    }
}
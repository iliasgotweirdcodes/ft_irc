#include "../includes/server.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"
#include "../includes/channel.hpp"
#include <sstream>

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
        std::string prefix = oldNick + "!" +
                             client->getUsername() + "@" + client->getHost();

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
        cmdPRIVMSG(client, params);
    else if (cmd == "JOIN")
        cmdJOIN(client, params);
    // else if (cmd == "MODE")
    //     cmdMODE(client, params);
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
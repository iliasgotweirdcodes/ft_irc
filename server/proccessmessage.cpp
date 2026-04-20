#include "../includes/server.hpp"
#include "../includes/client.hpp"
#include <sstream>

void Server::process_message(Client *client)
{
    std::string buf = client->get_buffer();

    while (true)
    {
        size_t pos = buf.find("\r\n");
        if (pos == std::string::npos)
        {
            // Also handle bare \n clients
            pos = buf.find('\n');
            if (pos == std::string::npos)
                break;
        }
        std::string line = buf.substr(0, pos);
        buf.erase(0, pos + (buf[pos] == '\r' ? 2 : 1));
        //std::cout << buf << std::endl;
        if (!line.empty())
            parseAndexec(client, line);

        // Client might have been removed (QUIT)
        if (clients.find(client->getFd()) == clients.end())
            return;
    }
}

void Server::parseAndexec(Client* client, const std::string& line)
{
    std::string              cmd;
    std::vector<std::string> params;

    std::string rest = line;

    // Skip optional prefix (starts with ':')
    if (!rest.empty() && rest[0] == ':')
    {
        size_t sp = rest.find(' ');
        if (sp == std::string::npos)
            return;
        rest = rest.substr(sp + 1);
    }

    // Extract command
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

    // Uppercase command
    for (size_t i = 0; i < cmd.size(); ++i)
        cmd[i] = std::toupper((unsigned char)cmd[i]);

    // Parse parameters
    while (!rest.empty())
    {
        if (rest[0] == ':')
        {
            // Trailing parameter — everything after ':'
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
        // Skip extra spaces
        while (!rest.empty() && rest[0] == ' ')
            rest.erase(0, 1);
    }

    std::cout << "[Recv fd=" << client->getFd() << "] "
              << cmd;
    for (size_t i = 0; i < params.size(); ++i)
        std::cout << " " << params[i];
    if (!client->getRegistered())
    {
        clientAutontication(client, cmd, params);
        return;
    }
    //clientAutontication(client, splitIRC(line));
    //std::cout << "im workig here" << std::endl;
    // ── Dispatch ──────────────────────────────────────────────────────────────

    // if      (cmd == "PASS")
    // {
    //     std::cout << "PASS COMMAND" << std::endl;
    // }  
    // else if (cmd == "NICK")
    // {
    //     std::cout << "NICK COMMAND" << std::endl;
    // } 
    // else if (cmd == "USER")
    // {
    //     std::cout << "USER COMMAND" << std::endl;
    // }  
    // else if (cmd == "PING")
    // {
    //     std::cout << "PING COMMAND" << std::endl;
    // }  
    // else if (cmd == "QUIT")
    // {
    //     std::cout << "QUIT COMMAND" << std::endl;
    // }   
    // else if (cmd == "JOIN")
    // {
    //     std::cout << "JOIN COMMAND" << std::endl;
    // }
    // else if (cmd == "PART")
    // {
    //     std::cout << "PART COMMAND" << std::endl;
    // }
    // else if (cmd == "PRIVMSG")
    // {
    //     std::cout << "PRIVMSG COMMAND" << std::endl;
    // }
    // else if (cmd == "NOTICE")
    // {
    //     std::cout << "NOTICE COMMAND" << std::endl;
    // } 
    // else if (cmd == "KICK")
    // {
    //     std::cout << "KICK COMMAND" << std::endl;
    // }
    // else if (cmd == "INVITE")
    // {
    //     std::cout << "INVITE COMMAND" << std::endl;
    // }
    // else if (cmd == "TOPIC")
    // {
    //     std::cout << "TOPIC COMMAND" << std::endl;
    // }
    // else if (cmd == "MODE")
    // {
    //     std::cout << "MODE COMMAND" << std::endl;
    // } 
    // else if (cmd == "WHO")
    // {
    //     std::cout << "WHO COMMAND" << std::endl;
    // } 
    // else if (cmd == "WHOIS")
    // {
    //     std::cout << "WHOIS COMMAND" << std::endl;
    // }
    // else if (cmd == "LIST")
    // {
    //     std::cout << "LIST COMMAND" << std::endl;
    // }
    // else if (cmd == "NAMES")
    // {
    //     std::cout << "NAMES COMMAND" << std::endl;
    // }
    // else if (cmd == "MOTD")
    // {
    //     std::cout << "MOTD COMMAND" << std::endl;
    // }
    // else if (cmd == "OPER")
    // {
    //     std::cout << "OPER COMMAND" << std::endl;
    // }
    // else if (cmd == "CAP")
    // {
    //     std::cout << "CAP COMMAND" << std::endl;
    // }  
    // else
    // {
    //     if (client->getRegistered())
    //     {
    //         sendReply(*client,
    //             " :Unknown command\r\n");
    //     }
    // }
}

void Server::clientAutontication(Client *client, const std::string &cmd, const std::vector<std::string> &params)
{
    if (cmd == "PASS")
    {
        if (client->getPassReceived())
        {
            sendReply(*client, "ERR_ALREADYREGISTERED\r\n");
            return;
        }

        if (params.size() < 1)
        {
            sendReply(*client, "ERR_NEEDMOREPARAMS\r\n");
            return;
        }

        if (params[0] == this->password)
        {
            client->setPassReceived(true);
            sendReply(*client, "PASS_SEC\r\n");
        }
        else
        {
            sendReply(*client, "ERR_PASSWDMISMATCH\r\n");
        }

        tryRegister(*client);
    }
    else if (cmd == "NICK")
    {
        if (params.size() < 1)
        {
            sendReply(*client, "ERR_NEEDMOREPARAMS\r\n");
            return;
        }

        client->setNickname(params[0]);

        tryRegister(*client);
    }
    else if (cmd == "USER")
    {
        if (client->getRegistered())
        {
            sendReply(*client, "ERR_ALREADYREGISTERED\r\n");
            return;
        }

        if (params.size() < 4)
        {
            sendReply(*client, "ERR_NEEDMOREPARAMS\r\n");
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
        sendReply(*client, " :You have not registered\r\n");
    }
}

// void Server::clientAutontication(Client *client,std::vector<std::string> line)
// {
//     //std::cout << line[0] << "wertyuiop[]" << std::endl;
//     if (line[0] == "PASS")
//     {
//         if (client->getPassReceived() == true)
//         {
//             std::cout << "passsssssssssssssssss" << std::endl;
//         }
//         else if (line[1] == this->password)
//         {
//             client->setPassReceived(true);
//         }
//         else
//         {
//             sendReply(*client, "incorect password\r\n");
//         }
//     }
//     else if(line[0] == "NICK")
//     {
//         if (client->getPassReceived() == false)
//             sendReply(*client, "set password\r\n");
//         else
//             client->setNickname(line[1]);
//     }
//     else if (line[0] == "USER")
//     {
//         if (client->getPassReceived() == false)
//             sendReply(*client, "set password\r\n");
//         else if (client->getRegistered() == true)
//         {
//             sendReply(*client, "ERR_ALREADYREGISTRED\r\n");
//         }
//         else if (line.size() != 5)
//         {
//             sendReply(*client, "ERR_NEEDMOREPARAMS \r\n");
//         }
//         else
//         {
//             client->setUsername(line[1]);
//             client->setHostname(line[2]);
//             client->setServername(line[3]);
//             client->setRealname(line[4]);
//         }
//         //client->setRegistred(true);
//         tryRegister(*client);
//     }
//     else
//     {
//         sendReply(*client, " :You have not registered\r\n");
//         return;
//     }
// }

std::vector<std::string> Server::splitIRC(const std::string& line)
{
    std::vector<std::string> result;
    std::stringstream ss(line);
    std::string word;

    while (ss >> word)
    {
        if (word != ":")
            result.push_back(word);
    }

    return result;
}
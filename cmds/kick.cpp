
#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

// KICK <channel> <user> [<comment>]
void Server::cmdKICK(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    std::string nick = safeNick(c);
    if (params.size() < 2)
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "KICK"));
        return;
    }

    const std::string& chanName = params[0];
    const std::string& targetNick = params[1];

    std::string reason;
    if(params.size() >= 3 && !params[2].empty())
        reason = params[2];
    else
        reason = nick;
    Channel* ch = getChannel(chanName);
    if (!ch)
    {
        c->sendMessage(ERR_NOSUCHCHANNEL(nick, chanName));
        return;
    }
    if(!ch->isClientInChannel(c->getFd()))
    {
        c->sendMessage(ERR_NOTONCHANNEL(nick, chanName));
        return;
    }
    if (!ch->isOperator(c->getFd()))
    {
        c->sendMessage(ERR_CHANOPRIVSNEEDED(nick, chanName));
        return;
    }

    Client* target = getClientByNick(targetNick);
    if (!target)
    {
        c->sendMessage(ERR_NOSUCHNICK(nick, targetNick));
        return;
    }
    if (!ch->isClientInChannel(target->getFd()))
    {
        c->sendMessage(ERR_USERNOTINCHANNEL(nick, targetNick, chanName));
        return;
    }

    // Broadcast KICK to all members (including kicker and victim)
    ch->broadcast(RPL_KICK(makePrefix(c), chanName, targetNick, reason), -1);

    // Remove target from channel
    ch->removeClient(target->getFd());

    // If the kicked client was an operator, remove from operators list too
    ch->removeOperator(target->getFd());

    // Cleanup channel if empty
    removeChannelIfEmpty(chanName);
}
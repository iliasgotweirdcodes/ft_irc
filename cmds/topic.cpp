
#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

// TOPIC <channel> [<topic>]
void Server::cmdTOPIC(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    std::string nick = safeNick(c);

    if (params.size() < 1)
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "TOPIC"));
        return;
    }

    const std::string& chanName = params[0];

    Channel* ch = getChannel(chanName);
    if (!ch)
    {
        c->sendMessage(ERR_NOSUCHCHANNEL(nick, chanName));
        return;
    }

    if (!ch->isClientInChannel(c->getFd()))
    {
        c->sendMessage(ERR_NOTONCHANNEL(nick, chanName));
        return;
    }

    // View topic
    if (params.size() == 1)
    {
        if (ch->getTopic().empty())
            c->sendMessage(RPL_NOTOPIC(nick, chanName));
        else
            c->sendMessage(RPL_TOPIC(nick, chanName, ch->getTopic()));
        return;
    }

    // Set topic (restricted by +t)
    if (ch->isTopicRestricted() && !ch->isOperator(c->getFd()))
    {
        c->sendMessage(ERR_CHANOPRIVSNEEDED(nick, chanName));
        return;
    }

    if (ch->setTopic(c, params[1]))
        ch->broadcast(RPL_TOPICCHANGE(makePrefix(c), chanName, ch->getTopic()), -1);
}
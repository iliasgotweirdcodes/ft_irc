
#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

void Server::cmdINVITE(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    std::string nick = safeNick(c);

    if (params.size() < 2)
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "INVITE"));
        return;
    }

    const std::string& targetNick = params[0];
    const std::string& chanName   = params[1];

    Client* target = getClientByNick(targetNick);
    if (!target)
    {
        c->sendMessage(ERR_NOSUCHNICK(nick, targetNick));
        return;
    }

    Channel* ch = getChannel(chanName);

    if (!ch)
    {
        c->sendMessage(RPL_INVITING(nick, targetNick, chanName));
        target->sendMessage(RPL_INVITE(makePrefix(c), targetNick, chanName));
        return;
    }

    if (!ch->isClientInChannel(c->getFd()))
    {
        c->sendMessage(ERR_NOTONCHANNEL(nick, chanName));
        return;
    }

    if (ch->isClientInChannel(target->getFd()))
    {
        c->sendMessage(ERR_USERONCHANNEL(nick, targetNick, chanName));
        return;
    }

    if (ch->isInviteOnly() && !ch->isOperator(c->getFd()))
    {
        c->sendMessage(ERR_CHANOPRIVSNEEDED(nick, chanName));
        return;
    }

    ch->addInvited(target);

    c->sendMessage(RPL_INVITING(nick, targetNick, chanName));
    target->sendMessage(RPL_INVITE(makePrefix(c), targetNick, chanName));
}
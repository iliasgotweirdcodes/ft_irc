#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

// INVITE <nickname> <channel>
void Server::cmdINVITE(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    const std::string nick = safeNick(c);

    if (params.size() < 2)
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "INVITE"));
        return;
    }

    const std::string& targetNick = params[0];
    const std::string& chanName   = params[1];

    // target must exist
    Client* target = getClientByNick(targetNick);
    if (!target)
    {
        c->sendMessage(ERR_NOSUCHNICK(nick, targetNick));
        return;
    }

    Channel* ch = getChannel(chanName);

    // RFC: channel doesn't have to exist.
    // If it doesn't exist, we still send the INVITE message (no channel checks possible).
    if (!ch)
    {
        c->sendMessage(RPL_INVITING(nick, targetNick, chanName));
        target->sendMessage(RPL_INVITE(makePrefix(c), targetNick, chanName));
        return;
    }

    // If channel exists, inviter must be on it
    if (!ch->isClientInChannel(c->getFd()))
    {
        c->sendMessage(ERR_NOTONCHANNEL(nick, chanName));
        return;
    }

    // If target already on channel
    if (ch->isClientInChannel(target->getFd()))
    {
        c->sendMessage(ERR_USERONCHANNEL(nick, targetNick, chanName));
        return;
    }

    // RFC: only require op if channel is invite-only (+i)
    if (ch->isInviteOnly() && !ch->isOperator(c->getFd()))
    {
        c->sendMessage(ERR_CHANOPRIVSNEEDED(nick, chanName));
        return;
    }

    // Store invite (useful for +i JOIN checks)
    ch->addInvited(target);

    // Notify inviter + target
    c->sendMessage(RPL_INVITING(nick, targetNick, chanName));
    target->sendMessage(RPL_INVITE(makePrefix(c), targetNick, chanName));
}

#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

// PRIVMSG <receiver> :<text>
void Server::cmdPRIVMSG(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    const std::string nick = safeNick(c);

    if (params.size() < 1 || params[0].empty())
    {
        c->sendMessage(ERR_NORECIPIENT(nick, "PRIVMSG"));
        return;
    }
    if (params.size() < 2 || params[1].empty())
    {
        c->sendMessage(ERR_NOTEXTTOSEND(nick));
        return;
    }

    const std::string& target = params[0];
    const std::string& msgText = params[1];

    const std::string fullmsg = RPL_PRIVMSG(makePrefix(c), target, msgText);

    // Channel target
    if (!target.empty() && (target[0] == '#' || target[0] == '&'))
    {
        Channel* ch = getChannel(target);
        if (!ch)
        {
            c->sendMessage(ERR_NOSUCHCHANNEL(nick, target));
            return;
        }
        if (!ch->isClientInChannel(c->getFd()))
        {
            c->sendMessage(ERR_CANNOTSENDTOCHAN(nick, target));
            return;
        }

        ch->broadcast(fullmsg, c->getFd());
        return;
    }

    // Nick target
    Client* receiver = getClientByNick(target);
    if (!receiver)
    {
        c->sendMessage(ERR_NOSUCHNICK(nick, target));
        return;
    }

    receiver->sendMessage(fullmsg);
}

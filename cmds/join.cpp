
#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"

static std::vector<std::string> splitChanByComma(const std::string& s)
{
    std::vector<std::string> out;
    std::string cur;

    for (size_t i = 0; i < s.size(); i++)
    {
        if (s[i] == ',')
        {
            if (!cur.empty())
                out.push_back(cur);
            cur.clear();
        }
        else
            cur += s[i];
    }
    if (!cur.empty())
        out.push_back(cur);
    return out;
}

static bool isValidChannelName(const std::string& name)
{
    if (name.empty())
        return false;
    if (name[0] != '#' && name[0] != '&')
        return false;
    return true;
}

// JOIN <channel>{,<channel>} [<key>{,<key>}]
void Server::cmdJOIN(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    std::string nick = safeNick(c);

    if (params.size() < 1 || params[0].empty())
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "JOIN"));
        return;
    }

    std::vector<std::string> channels = splitChanByComma(params[0]);
    std::vector<std::string> keys;
    if (params.size() >= 2 && !params[1].empty())
        keys = splitChanByComma(params[1]);

    for (size_t i = 0; i < channels.size(); ++i)
    {
        std::string chanName = channels[i];
        std::string key;
        if (i < keys.size())
            key = keys[i];
        else
            key = "";

        if (!isValidChannelName(chanName))
        {
            c->sendMessage(ERR_BADCHANMASK(chanName));
            continue;
        }

        Channel* ch = getChannel(chanName);
        if (!ch)
        {
            ch = new Channel(chanName);
            if (!ch)
                throw std::runtime_error("bad allocation");
            _channels[chanName] = ch;
            ch->addOperator(c);
        }

        if (ch->isClientInChannel(c->getFd()))
            continue;

        // Enforce conditions (invite-only / key / limit)
        JoinResult jr = ch->canJoin(c, key);
        if (jr != JOIN_OK)
        {
            if (jr == JOIN_INVITE_ONLY)
                c->sendMessage(ERR_INVITEONLYCHAN(nick, chanName));
            else if (jr == JOIN_BAD_KEY)
                c->sendMessage(ERR_BADCHANNELKEY(nick, chanName));
            else if (jr == JOIN_FULL)
                c->sendMessage(ERR_CHANNELISFULL(nick, chanName));
            // JOIN_ALREADY_IN shouldn't happen due to check above
            continue;
        }

        // Join success
        ch->addClient(c);
        ch->removeInvited(c);

        // Broadcast JOIN to channel members (and include joiner)
        ch->broadcast(RPL_JOIN(makePrefix(c), chanName), -1);

        // RFC: send topic (RPL_TOPIC) then names (RPL_NAMREPLY includes the joiner)
        if (!ch->getTopic().empty())
            c->sendMessage(RPL_TOPIC(nick, chanName, ch->getTopic()));
        else
            c->sendMessage(RPL_NOTOPIC(nick, chanName));

        c->sendMessage(RPL_NAMREPLY(nick, "=", chanName, ch->buildNamesList()));
        c->sendMessage(RPL_ENDOFNAMES(nick, chanName));
    }
}
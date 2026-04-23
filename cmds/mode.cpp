
#include "../includes/server.hpp"
#include "../includes/channel.hpp"
#include "../includes/client.hpp"
#include "../includes/replies.hpp"
#include <sstream>
#include <cstdlib>

static bool isChannelName(const std::string& s)
{
    return (!s.empty() && (s[0] == '#' || s[0] == '&'));
}

static std::string intToString(int x)
{
    std::ostringstream oss;
    oss << x;
    return oss.str();
}

// Keep output grouped like "+it-klo"
static void appendMode(std::string& outModes, bool adding, char modeChar)
{
    char sign;
    if (adding)
        sign = '+';
    else
        sign = '-';

    if (outModes.empty() || outModes[outModes.size() - 1] != sign)
        outModes += sign;
    outModes += modeChar;
}

// For RPL_CHANNELMODEIS (324) flags
static std::string buildModeFlags(const Channel* ch)
{
    std::string m = "+";
    if (ch->isInviteOnly())
        m += "i";
    if (ch->isTopicRestricted())
        m += "t";
    if (!ch->getKey().empty())
        m += "k";
    if (ch->getUserLimit() > 0)
        m += "l";
    return m;
}

static std::string buildModeParams(const Channel* ch)
{
    if (ch->getUserLimit() > 0)
        return intToString(ch->getUserLimit());
    return "";
}


// MODE <channel> [<modes> [params...]]
void Server::cmdMODE(Client* c, const std::vector<std::string>& params)
{
    if (!c)
        return;

    std::string nick = safeNick(c);

    // MODE needs at least a target
    if (params.size() < 1 || params[0].empty())
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "MODE"));
        return;
    }

    const std::string target = params[0];

    // ft_irc: handle channel modes only
    if (!isChannelName(target))
    {
        c->sendMessage(ERR_UNKNOWNCOMMAND(nick, "MODE"));
        return;
    }

    Channel* ch = getChannel(target);
    if (!ch)
    {
        c->sendMessage(ERR_NOSUCHCHANNEL(nick, target));
        return;
    }

    // --------------------
    // Query: MODE #chan
    // --------------------
    if (params.size() == 1)
    {
        std::string flags = buildModeFlags(ch);
        std::string p = buildModeParams(ch);

        if (p.empty())
            c->sendMessage(RPL_CHANNELMODEIS(nick, target, flags));
        else
            c->sendMessage(RPL_CHANNELMODEIS_PARAMS(nick, target, flags, p));
        return;
    }

    // --------------------
    // Change: MODE #chan <modes> [args...]
    // --------------------
    if (!ch->isClientInChannel(c->getFd()))
    {
        c->sendMessage(ERR_NOTONCHANNEL(nick, target));
        return;
    }

    if (!ch->isOperator(c->getFd()))
    {
        c->sendMessage(ERR_CHANOPRIVSNEEDED(nick, target));
        return;
    }

    if (params.size() < 2 || params[1].empty())
    {
        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "MODE"));
        return;
    }

    const std::string modeStr = params[1];

    // ==========================================================
    // PASS 1 (VALIDATION ONLY): prevent partial application
    // ==========================================================
    {
        bool adding = true;
        size_t argIndex = 2;

        for (size_t i = 0; i < modeStr.size(); ++i)
        {
            char m = modeStr[i];

            if (m == '+') { adding = true;  continue; }
            if (m == '-') { adding = false; continue; }

            if (m == 'i' || m == 't')
            {
                continue;
            }
            else if (m == 'k')
            {
                if (adding)
                {
                    if (argIndex >= params.size())
                    {
                        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "MODE"));
                        return;
                    }
                    argIndex++; // consume key
                }
            }
            else if (m == 'l')
            {
                if (adding)
                {
                    if (argIndex >= params.size())
                    {
                        c->sendMessage(ERR_NEEDMOREPARAMS(nick, "MODE"));
                        return;
                    }
                    argIndex++; // consume limit
                }
            }
            else if (m == 'o')
            {
                if (argIndex >= params.size())
                {
                    c->sendMessage(ERR_NEEDMOREPARAMS(nick, "MODE"));
                    return;
                }

                std::string opNick = params[argIndex++];

                Client* targetCl = getClientByNick(opNick);
                if (!targetCl)
                {
                    c->sendMessage(ERR_NOSUCHNICK(nick, opNick));
                    return;
                }
                if (!ch->isClientInChannel(targetCl->getFd()))
                {
                    c->sendMessage(ERR_USERNOTINCHANNEL(nick, opNick, target));
                    return;
                }
            }
            else
            {
                c->sendMessage(ERR_UNKNOWNMODE(nick, std::string(1, m)));
                return;
            }
        }
    }

    // ==========================================================
    // PASS 2 (APPLY): now it is safe to mutate channel state
    // ==========================================================
    bool adding = true;
    size_t argIndex = 2;

    std::string outModes;
    std::string outParams;
    bool anyChange = false;

    for (size_t i = 0; i < modeStr.size(); ++i)
    {
        char m = modeStr[i];

        if (m == '+')
        {
            adding = true; 
            continue;
        }
        if (m == '-')
        {
            adding = false;
            continue; 
        }

        if (m == 'i')
        {
            ch->setInviteOnly(adding);
            appendMode(outModes, adding, 'i');
            anyChange = true;
        }
        else if (m == 't')
        {
            ch->setTopicRestricted(adding);
            appendMode(outModes, adding, 't');
            anyChange = true;
        }
        else if (m == 'k')
        {
            if (adding)
            {
                std::string key = params[argIndex++];
                ch->setKey(key);

                appendMode(outModes, true, 'k');
                if (!outParams.empty()) outParams += " ";
                outParams += key;

                anyChange = true;
            }
            else
            {
                ch->setKey("");
                appendMode(outModes, false, 'k');
                anyChange = true;
            }
        }
        else if (m == 'l')
        {
            if (adding)
            {
                std::string limStr = params[argIndex++];
                int limit = std::atoi(limStr.c_str());
                if (limit <= 0)
                    limit = 0;

                ch->setUserLimit(limit);

                appendMode(outModes, true, 'l');
                if (!outParams.empty()) outParams += " ";
                outParams += limStr;

                anyChange = true;
            }
            else
            {
                ch->setUserLimit(0);
                appendMode(outModes, false, 'l');
                anyChange = true;
            }
        }
        else if (m == 'o')
        {
            std::string opNick = params[argIndex++];
            Client* targetCl = getClientByNick(opNick);
            // safe: already validated
            if (adding)
                ch->addOperator(targetCl);
            else
                ch->removeOperator(targetCl->getFd());

            appendMode(outModes, adding, 'o');
            if (!outParams.empty()) outParams += " ";
            outParams += opNick;

            anyChange = true;
        }
        // no "else" here: unknown mode already validated in pass 1
    }

    if (!anyChange)
        return;

    std::string prefix = makePrefix(c);
    if (outParams.empty())
        ch->broadcast(RPL_MODE(prefix, target, outModes), -1);
    else
        ch->broadcast(RPL_MODE_PARAMS(prefix, target, outModes, outParams), -1);
}

#include "../includes/channel.hpp"
#include "../includes/client.hpp"

Channel::Channel(const std::string& name) : _name(name), _topic(""), _clients(),
    _operators(), _invited(), _inviteOnly(false),
    _topicRestricted(false), _key(""), _userLimit(0)
{}

Channel::~Channel()
{}

std::string Channel::getName() const
{
    return _name;
}

std::string Channel::getTopic() const
{
    return _topic;
}

bool Channel::isInviteOnly() const
{
    return _inviteOnly;
}

bool Channel::isTopicRestricted() const
{
    return _topicRestricted;
}

const std::string& Channel::getKey() const
{
    return _key;
}

int Channel::getUserLimit() const
{
    return _userLimit;
}

void Channel::setInviteOnly(bool flag)
{
    _inviteOnly = flag;
}
void Channel::setTopicRestricted(bool flag)
{
    _topicRestricted = flag;
}

void Channel::setKey(const std::string& key)
{
    _key = key;
}

void Channel::setUserLimit(int val)
{
    if (val <= 0)
        _userLimit = 0;
    else
        _userLimit = val;
}

bool Channel::isClientInChannel(int fd) const
{
    for (std::vector<Client*>::const_iterator it = _clients.begin(); it != _clients.end(); it++)
    {
        if (*it && (*it)->getFd() == fd)
            return true;
    }
    return false;
}

void Channel::addClient(Client* client)
{
    if (!client)
        return;

    if (isClientInChannel(client->getFd()))
        return;

    bool wasEmpty = _clients.empty();
    _clients.push_back(client);

    if (wasEmpty)
        addOperator(client);
}


static void eraseByFd(std::vector<Client*>& v, int fd)
{
    for (std::vector<Client*>::iterator it = v.begin(); it != v.end();)
    {
        if (*it && (*it)->getFd() == fd)
            it = v.erase(it);
        else
            it++;
    }
}

void Channel::removeClient(int fd)
{
    eraseByFd(_clients, fd);
    eraseByFd(_operators, fd);
    eraseByFd(_invited, fd);
}

bool Channel::isOperator(int fd) const
{
    for (std::vector<Client*>::const_iterator it = _operators.begin(); it != _operators.end(); it++)
    {
        if (*it && (*it)->getFd() == fd)
            return true;
    }
    return false;
}

void Channel::addOperator(Client* client)
{
    if (!client)
        return;

    int fd = client->getFd();
    if (!isClientInChannel(fd))
        return;

    if (isOperator(fd))
        return;

    _operators.push_back(client);
}

void Channel::removeOperator(int fd)
{
    eraseByFd(_operators, fd);
}

void Channel::addInvited(Client* client)
{
    if (!client)
        return;

    for (std::vector<Client*>::const_iterator it = _invited.begin(); it != _invited.end(); it++)
    {
        if (*it == client)
            return;
    }
    _invited.push_back(client);
}

bool Channel::isInvited(Client* client) const
{
    if (!client)
        return false;

    for (std::vector<Client*>::const_iterator it = _invited.begin(); it != _invited.end(); it++)
    {
        if (*it == client)
            return true;
    }
    return false;
}

void Channel::removeInvited(Client* client)
{
    if (!client)
        return;

    for (std::vector<Client*>::iterator it = _invited.begin(); it != _invited.end();)
    {
        if (*it == client)
            it = _invited.erase(it);
        else
            it++;
    }
}

bool Channel::setTopic(Client* client, const std::string& topic)
{
    if (!client)
        return false;

    int fd = client->getFd();

    if (!isClientInChannel(fd))
        return false;

    if (_topicRestricted && !isOperator(fd))
        return false;

    _topic = topic;
    return true;
}

void Channel::broadcast(const std::string& msg, int senderFd)
{
    for (std::vector<Client*>::iterator it = _clients.begin(); it != _clients.end(); it++)
    {
        Client* c = *it;
        if (!c)
            continue;
        if (senderFd != -1 && c->getFd() == senderFd)
            continue;
        c->sendMessage(msg);
    }
}

void Channel::kick(Client* target, Client* by, const std::string& /*reason*/) 
{
    if (!target || !by)
        return;

    if (!isOperator(by->getFd()))
        return;

    if (!isClientInChannel(target->getFd()))
        return;

    removeClient(target->getFd());
}

JoinResult Channel::canJoin(Client* client, const std::string& key) const
{
    if (!client)
        return JOIN_INVITE_ONLY;

    int fd = client->getFd(); 

    if (isClientInChannel(fd))
        return JOIN_ALREADY_IN;

    if (_userLimit > 0 && (int)_clients.size() >= _userLimit)
        return JOIN_FULL;

    if (!_key.empty() && key != _key)
        return JOIN_BAD_KEY;

    if (_inviteOnly && !isInvited(client))
        return JOIN_INVITE_ONLY;

    return JOIN_OK;
}

bool Channel::isEmpty() const
{
    return _clients.empty();
}

std::string Channel::buildNamesList() const
{
    std::string out;
    for (std::vector<Client*>::const_iterator it = _clients.begin(); it != _clients.end(); it++)
    {
        Client* c = *it;
        if (!c)
            continue;

        if (!out.empty())
            out += " ";
        if (isOperator(c->getFd()))
            out += "@";
        out += c->getNickname();
    }
    return out;
}
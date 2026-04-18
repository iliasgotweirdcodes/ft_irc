#include "../includes/channel.hpp"
#include "../includes/client.hpp"

namespace {
    bool hasFd(const std::vector<Client*>& clients, int fd) {
        for (std::vector<Client*>::const_iterator it = clients.begin(); it != clients.end(); ++it) {
            if (*it && (*it)->getFd() == fd)
                return true;
        }
        return false;
    }

    void eraseByFd(std::vector<Client*>& clients, int fd) {
        for (std::vector<Client*>::iterator it = clients.begin(); it != clients.end();) {
            if (*it && (*it)->getFd() == fd)
                it = clients.erase(it);
            else
                ++it;
        }
    }
}

Channel::Channel(const std::string& name)
    : _name(name), _topic(""), _inviteOnly(false), _topicRestricted(false), _key(""), _userLimit(0) {}

Channel::~Channel() {}

std::string Channel::getName() const {
    return _name;
}

std::string Channel::getTopic() const {
    return _topic;
}

bool Channel::isInviteOnly() const {
    return _inviteOnly;
}

bool Channel::isTopicRestricted() const {
    return _topicRestricted;
}

const std::string& Channel::getKey() const {
    return _key;
}

int Channel::getUserLimit() const {
    return _userLimit;
}

void Channel::setInviteOnly(bool flag) {
    _inviteOnly = flag;
}

void Channel::setTopicRestricted(bool flag) {
    _topicRestricted = flag;
}

void Channel::setKey(const std::string& key) {
    _key = key;
}

void Channel::setUserLimit(int val) {
    _userLimit = (val > 0) ? val : 0;
}

void Channel::setTopic(Client* client, const std::string& topic) {
    if (_topicRestricted) {
        if (!client || !isOperator(client->getFd()))
            return;
    }
    _topic = topic;
}

void Channel::addClient(Client* client) {
    if (!client || isClientInChannel(client->getFd()))
        return;
    const bool wasEmpty = _clients.empty();
    _clients.push_back(client);
    if (wasEmpty)
        addOperator(client);
}

void Channel::removeClient(int fd) {
    eraseByFd(_clients, fd);
    eraseByFd(_operators, fd);
    eraseByFd(_invited, fd);
}

bool Channel::isClientInChannel(int fd) const {
    return hasFd(_clients, fd);
}

void Channel::addOperator(Client* client) {
    if (!client || !isClientInChannel(client->getFd()) || isOperator(client->getFd()))
        return;
    _operators.push_back(client);
}

void Channel::removeOperator(int fd) {
    eraseByFd(_operators, fd);
}

bool Channel::isOperator(int fd) const {
    return hasFd(_operators, fd);
}

void Channel::addInvited(Client* client) {
    if (!client || isInvited(client))
        return;
    _invited.push_back(client);
}

bool Channel::isInvited(Client* client) const {
    if (!client)
        return false;
    return hasFd(_invited, client->getFd());
}

void Channel::removeInvited(Client* client) {
    if (!client)
        return;
    eraseByFd(_invited, client->getFd());
}

void Channel::broadcast(const std::string& msg, int senderFd) {
    for (std::vector<Client*>::iterator it = _clients.begin(); it != _clients.end(); ++it) {
        if (!*it)
            continue;
        if (senderFd != -1 && (*it)->getFd() == senderFd)
            continue;
        (*it)->sendMessage(msg);
    }
}

void Channel::kick(Client* target, Client* by, const std::string& reason) {
    (void)reason;
    if (!target || !by)
        return;
    if (!isOperator(by->getFd()) || !isClientInChannel(target->getFd()))
        return;
    removeClient(target->getFd());
}

JoinResult Channel::canJoin(Client* client, const std::string& key) const {
    if (!client)
        return JOIN_INVITE_ONLY;
    if (isClientInChannel(client->getFd()))
        return JOIN_ALREADY_IN;
    if (_userLimit > 0 && static_cast<int>(_clients.size()) >= _userLimit)
        return JOIN_FULL;
    if (!_key.empty() && _key != key)
        return JOIN_BAD_KEY;
    if (_inviteOnly && !isInvited(client))
        return JOIN_INVITE_ONLY;
    return JOIN_OK;
}

bool Channel::isEmpty() const {
    return _clients.empty();
}

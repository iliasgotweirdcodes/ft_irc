
#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <string>
#include <vector>
#include <algorithm>
#include "../includes/replies.hpp"

class Client;

enum JoinResult {
    JOIN_OK,
    JOIN_ALREADY_IN,
    JOIN_INVITE_ONLY,
    JOIN_BAD_KEY,
    JOIN_FULL
};

class Channel {
    private:
        std::string _name;
        std::string _topic;

        std::vector<Client*> _clients;
        std::vector<Client*> _operators;
        std::vector<Client*> _invited;

        bool _inviteOnly;
        bool _topicRestricted;
        std::string _key;
        int _userLimit;

    public:
        Channel(const std::string& name);
        ~Channel();

        // getters
        std::string getName() const;
        std::string getTopic() const;

        bool isInviteOnly() const;
        bool isTopicRestricted() const;
        const std::string& getKey() const;
        int getUserLimit() const;

        // modes
        void setInviteOnly(bool flag);
        void setTopicRestricted(bool flag);
        void setKey(const std::string& key);
        void setUserLimit(int val);

        // topic
        bool setTopic(Client* client, const std::string& topic);

        // clients
        void addClient(Client* client);
        void removeClient(int fd);
        bool isClientInChannel(int fd) const;

        // operators
        void addOperator(Client* client);
        void removeOperator(int fd);
        bool isOperator(int fd) const;

        // invite
        void addInvited(Client* client);
        bool isInvited(Client* client) const;
        void removeInvited(Client *client);

        // actions
        void broadcast(const std::string& msg, int senderFd);

        // join logic
        JoinResult canJoin(Client* client, const std::string& key) const;

        bool isEmpty() const;

        std::string buildNamesList() const;
};

#endif
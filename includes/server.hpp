#ifndef SERVER_HPP
#define SERVER_HPP

#include <map>
#include <vector>
#include <string>
#include <iostream>
#include <poll.h>
#include <vector>
#include <unistd.h>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <signal.h>
#include <fcntl.h>


class Client;
class Channel;
class QuizBot;

class Server {
    private:
        int port;
        std::string password;
        int serverSocket;
        std::map<int, Client*> clients;
        std::vector<struct pollfd> fds;
        std::map<std::string, Channel*> _channels;

        void cmdTOPIC(Client* c, const std::vector<std::string>& params);
        void cmdKICK(Client* c, const std::vector<std::string>& params);
        void cmdMODE(Client* c, const std::vector<std::string>& params);
        void cmdINVITE(Client* c, const std::vector<std::string>& params);
        void cmdPRIVMSG(Client* c, const std::vector<std::string>& params);
        void cmdJOIN(Client* c, const std::vector<std::string>& params);

        std::string safeNick(Client* c) const;
        std::string makePrefix(Client* c) const;
        Client* getClientByNick(const std::string& nick);

    public:
        Server(int port, const std::string& password);
        ~Server();

        void init();
        void run();
        int acceptClient();
        void removeClient(int fd);
        Client* getClient(int fd);
        void tryRegister(Client& client);
        void sendReply(Client& client, const std::string& msg);
        void process_message(Client *client);
        void parseAndexec(Client* client, const std::string& line);
        void clientAuthentication(Client *client, const std::string &cmd, const std::vector<std::string> &params);
        void handlecmds(Client *client,const std::string& cmd, const std::vector<std::string>& params);
        static std::string get_ip_add(void);

        void handleClientMessage(int fd);

        static int get_port(void);

        Channel* getChannel(const std::string& name);
        Channel* getOrCreateChannel(const std::string& name);
        void removeChannelIfEmpty(const std::string& name);
        void handle_nick(Client *client, const std::vector<std::string> &params);
        bool nicknameExists(const std::string& nick);
};

#endif
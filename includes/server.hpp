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


class Client;
class Channel;

class Server {
    private:
        int port;
        std::string password;
        int serverSocket;

        std::map<int, Client*> clients;       // key = socket fd
        std::vector<struct pollfd> fds; 
        std::map<std::string, Channel*> _channels;

        // commands :
        void cmdJOIN(Client* c, const std::vector<std::string>& args);
        void cmdPART(Client* c, const std::vector<std::string>& args);
        void cmdTOPIC(Client* c, const std::vector<std::string>& args);
        void cmdKICK(Client* c, const std::vector<std::string>& args);
        void cmdMODE(Client* c, const std::vector<std::string>& args);
        void cmdINVITE(Client* c, const std::vector<std::string>& args);
        void cmdPRIVMSG(Client* c, const std::vector<std::string>& args);

        // helpers
        std::string safeNick(Client* c) const;
        std::string makePrefix(Client* c) const;
        Client* getClientByNick(const std::string& nick);

    public:
        //Server();
        Server(int port, const std::string& password);
        ~Server();

        void init();                 // Create socket, bind, listen
        void run();                  // Main loop (poll/select)
        int acceptClient();         // Accept new connection
        void removeClient(int fd);   // Disconnect client cleanly

        void handleClientMessage(int fd); // Read + process client input

        Client* getClient(int fd);
        //Channel* getChannel(const std::string& name);

        //void createChannel(const std::string& name);

        //channel methods
        Channel* getChannel(const std::string& name);
        Channel* getOrCreateChannel(const std::string& name);
        void removeChannelIfEmpty(const std::string& name);
};

#endif
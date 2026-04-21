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

    std::map<int, Client *> clients;       // key = socket fd
    std::vector<struct pollfd> fds; 
    //std::map<std::string, Channel*> _channels;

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
    void tryRegister(Client& client);
    void sendReply(Client& client, const std::string& msg);
    void process_message(Client *client);
    void parseAndexec(Client* client, const std::string& line);
    void clientAuthentication(Client *client,
                                 const std::string &cmd,
                                 const std::vector<std::string> &params);
    void handleQuit(Client* client, const std::vector<std::string>& params);
    void handlecmds(Client *client,const std::string& cmd, const std::vector<std::string>& params);
    //Channel* getChannel(const std::string& name);

    //void createChannel(const std::string& name);
};

#endif
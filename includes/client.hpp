#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <vector>
#include <unistd.h>
#include <sys/socket.h>
#include <string>

class Client {
private:
    int fd;
    std::string nickname;
    std::string username;
    std::string buffer;
    bool authenticated;

public:
    Client(int fd);
    Client(const Client& other);            // REQUIRED
    Client& operator=(const Client& other); // REQUIRED
    ~Client();

    int getFd() const;

    std::string getNickname() const;
    std::string getUsername() const;

    void setNickname(const std::string& nick);
    void setUsername(const std::string& user);

    void appendBuffer(const std::string& data);
    std::string extractMessage(); // Extract full IRC line (\r\n)

    bool isAuthenticated() const;
    void authenticate();

    void sendMessage(const std::string& msg);
};

#endif
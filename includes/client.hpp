#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <vector>
#include <unistd.h>
#include <sys/socket.h>
#include <string>
#include <iostream>

class Client {
    private:
        int fd;
        std::string nickname;
        std::string username;
        std::string hostname;
        std::string servername;
        std::string realname;
        std::string buffer;
        bool authenticated;
        bool    registered;      // NICK + USER + PASS all done
        bool    passReceived;
        std::string host;

    public:
        Client(int fd);
        Client(const Client& other);            // REQUIRED
        Client& operator=(const Client& other); // REQUIRED
        ~Client();

        int getFd() const;

        std::string getNickname() const;
        std::string getUsername() const;
        std::string getHostname() const;
        std::string getServername() const;
        std::string getRealname() const;
        bool getRegistered() const;
        bool getAutonticated() const;
        bool getPassReceived() const;
        std::string &get_buffer();
        void setHost(const std::string& h);
        const std::string& getHost() const;


        void setRegistred(bool registed);
        void setPassReceived(bool p_re);
        void setAutonticated(bool autonticated);
        void setNickname(const std::string& nick);
        void setUsername(const std::string& user);
        void setHostname(const std::string& hostname);
        void setServername(const std::string &servername);
        void setRealname(const std::string &realname);

        void appendBuffer(const std::string& data);
        std::string extractMessage(); // Extract full IRC line (\r\n)

        bool isAuthenticated() const;
        void authenticate();

        void sendMessage(const std::string& msg);
};

#endif
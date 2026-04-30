#ifndef QUIZBOT_HPP
#define QUIZBOT_HPP

#include <string>
#include <map>
#include <set>

// networking / syscalls
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>

// utils
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <cctype>
#include <cstring>

class QuizBot
{
private:
    int socketFd;
    std::string host;
    int port;
    std::string password;

    std::string nick;
    std::string user;

    // socket input buffer (TCP stream -> IRC lines)
    std::string inbuf;

    // channels this bot is currently in
    std::set<std::string> channels;
    // channel where quiz is currently active (simplest design)
    std::string activeChannel;

    // quiz database: Country -> Capital
    std::map<std::string, std::string> quizDB;

    std::string currentCountry;
    std::string currentAnswer;
    bool active;

    void loadDB(const std::string& file);

    // --- parsing helpers ---
    static std::string trimCRLF(std::string s);
    static std::string toLower(std::string s);
    static std::string parsePrefixNick(const std::string& line);

    static bool isPing(const std::string& line);
    static std::string parsePingToken(const std::string& line);
    static bool isNumeric001For(const std::string& line, const std::string& nick);

    static bool parsePrivmsg(const std::string& line, std::string& who, std::string& target, std::string& text);

    static bool parseInvite(const std::string& line, const std::string& myNick, std::string& whoInvited, std::string& channel);

    // host resolving (so "localhost" works too)
    static bool resolveHost(const std::string& h, in_addr& out);
    void closeSocket();

public:
    QuizBot(const std::string& host, int port, const std::string& pass);
    ~QuizBot();

    void connectToServer();
    void sendMsg(const std::string& msg);

    std::string startQuiz();
    std::string checkAnswer(const std::string& who, const std::string& msg);

    void run();
};

#endif
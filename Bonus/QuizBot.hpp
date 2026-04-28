#ifndef QUIZBOT_HPP
#define QUIZBOT_HPP

#include <string>
#include <map>

class QuizBot
{
private:
    int         socketFd;
    std::string host;
    int         port;
    std::string password;

    std::string nick;
    std::string user;

    std::map<std::string, std::string> quizDB;

    std::string currentCountry;
    std::string currentAnswer;
    bool active;


    void loadDB(const std::string& file);

public:
    QuizBot(std::string host, int port, std::string pass);
    ~QuizBot();

    void connectToServer();
    void sendMsg(const std::string& msg);
    void handleServerMessage(const std::string& msg);
    std::string startQuiz();
    std::string checkAnswer(const std::string& nick, const std::string& msg);
    void run();
};

#endif
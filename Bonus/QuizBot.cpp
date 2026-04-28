#include "QuizBot.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include <arpa/inet.h>


// ---------------- Constructor ----------------
QuizBot::QuizBot(std::string h, int p, std::string pass)
{
    host = h;
    port = p;
    password = pass;

    nick = "QuizBot";
    user = "quizbot";

    active = false;

    loadDB("bonus/quiz_db.txt");
    std::srand(std::time(NULL));
}

QuizBot::~QuizBot() {}

// ---------------- Network ----------------
void QuizBot::connectToServer()
{
    socketFd = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = inet_addr(host.c_str());

    if (connect(socketFd, (sockaddr*)&server, sizeof(server)) < 0)
    {
        std::cerr << "Connection failed\n";
        return;
    }

    sendMsg("PASS " + password + "\r\n");
    sendMsg("NICK QuizBot\r\n");
    sendMsg("USER quizbot 0 * :Quiz Bot\r\n");
    sendMsg("JOIN #quiz\r\n");
}

void QuizBot::sendMsg(const std::string& msg)
{
    send(socketFd, msg.c_str(), msg.size(), 0);
}

// ---------------- Load DB ----------------
void QuizBot::loadDB(const std::string& file)
{
    std::ifstream in(file.c_str());
    std::string line;

    while (std::getline(in, line))
    {
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string country, capital;

        std::getline(ss, country, '|');
        std::getline(ss, capital);

        quizDB[country] = capital;
    }
}

// ---------------- Quiz Logic ----------------
std::string QuizBot::startQuiz()
{
    if (quizDB.empty())
        return "No data\r\n";

    int i = rand() % quizDB.size();

    std::map<std::string, std::string>::iterator it = quizDB.begin();
    for (int j = 0; j < i; j++)
        ++it;

    currentCountry = it->first;
    currentAnswer = it->second;

    active = true;

    return "What is the capital of " + currentCountry + "?\r\n";
}

std::string QuizBot::checkAnswer(const std::string& nick, const std::string& msg)
{
    if (!active)
        return "";

    if (msg == currentAnswer)
    {
        active = false;
        return nick + " is correct!\r\n";
    }

    return "";
}

// ---------------- Message Handler ----------------
void QuizBot::handleServerMessage(const std::string& msg)
{
    if (msg.find("!quiz start") != std::string::npos)
    {
        std::string q = startQuiz();
        sendMsg("PRIVMSG #quiz :" + q + "\r\n");
    }

    std::string res = checkAnswer(nick, msg);
    if (!res.empty())
        sendMsg("PRIVMSG #quiz :" + res + "\r\n");
}

// ---------------- Main Loop ----------------
void QuizBot::run()
{
    connectToServer();

    char buffer[512];

    while (1)
    {
        int r = recv(socketFd, buffer, 1023, 0);
        if (r <= 0)
            continue;

        buffer[r] = '\0';
    
        handleServerMessage(std::string(buffer));
    }
}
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
    gameStarted = false;
    playerCount = 0;

    loadDB("bonus/quiz_db.txt");
    std::srand(std::time(NULL));
}

QuizBot::~QuizBot() {}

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
        exit(1);
    }

    sendMsg("PASS " + password + "\r\n");
    sendMsg("NICK " + nick + "\r\n");
    sendMsg("USER " + user + " 0 * :Quiz Bot\r\n");

    sleep(1);
    sendMsg("JOIN #chan\r\n");
}

void QuizBot::sendMsg(const std::string& msg)
{
    send(socketFd, msg.c_str(), msg.size(), 0);
}

// ---------------- Quiz Logic ----------------
std::string QuizBot::startQuiz()
{
    if (quizDB.empty())
        return "No data";

    int i = rand() % quizDB.size();

    std::map<std::string, std::string>::iterator it = quizDB.begin();
    for (int j = 0; j < i; j++)
        ++it;

    currentCountry = it->first;
    currentAnswer = it->second;

    active = true;

    return "What is the capital of " + currentCountry + "?";
}

std::string QuizBot::checkAnswer(const std::string& nick, const std::string& msg)
{
    if (!active)
        return "";

    if (msg == currentAnswer)
    {
        active = false;
        return nick + " is correct!";
    }

    return "";
}

// ---------------- Main Loop ----------------
void QuizBot::run()
{
    connectToServer();

    char buffer[1024];

    while (1)
    {
        int r = recv(socketFd, buffer, 1023, 0);
        if (r <= 0)
            continue;

        buffer[r] = '\0';
        std::string msg(buffer);

        std::cout << "RECV: " << msg << std::endl;

        // -------- Detect JOIN --------
        if (msg.find("JOIN #chan") != std::string::npos)
        {
            playerCount++;
            std::cout << "Players in channel: " << playerCount << std::endl;
        }

        // -------- Start Quiz --------
        if (!gameStarted && playerCount >= 2)
        {
            sleep(1);
            std::string q = startQuiz();
            sendMsg("PRIVMSG #chan :" + q + "\r\n");
            gameStarted = true;
        }

        // -------- Parse sender --------
        size_t ex = msg.find('!');
        std::string sender = "unknown";

        if (!msg.empty() && msg[0] == ':' && ex != std::string::npos)
            sender = msg.substr(1, ex - 1);

        // -------- Parse message --------
        size_t pos = msg.find(" :");
        if (pos == std::string::npos)
            continue;

        std::string text = msg.substr(pos + 2);

        // -------- Check answer --------
        std::string res = checkAnswer(sender, text);

        if (!res.empty())
        {
            sendMsg("PRIVMSG #chan :" + res + "\r\n");

            sleep(1);

            std::string next = startQuiz();
            sendMsg("PRIVMSG #chan :" + next + "\r\n");
        }
    }
}
#include "QuizBot.hpp"
#include "../includes/replies.hpp"


static std::string trimCRLF(std::string s)
{
    while (!s.empty() && (s[s.size() - 1] == '\r' || s[s.size() - 1] == '\n'))
        s.erase(s.size() - 1);
    return s;
}

static std::string toLower(std::string s)
{
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    return s;
}

static std::string parsePrefixNick(const std::string& line)
{
    // :nick!user@host ...
    if (line.empty() || line[0] != ':')
        return "";
    size_t bang = line.find('!');
    if (bang == std::string::npos)
        return "";
    return line.substr(1, bang - 1);
}

static bool isNumeric001For(const std::string& line, const std::string& nick)
{
    return line.find(" 001 " + nick + " ") != std::string::npos;
}

static bool isPing(const std::string& line)
{
    return line.compare(0, 4, "PING") == 0;
}

static std::string parsePingToken(const std::string& line)
{
    // "PING :token"
    size_t sp = line.find(' ');
    if (sp == std::string::npos)
        return "";
    std::string tok = trimCRLF(line.substr(sp + 1));
    if (!tok.empty() && tok[0] == ':')
        tok = tok.substr(1);
    return tok;
}

static bool isJoinToChan(const std::string& line, const std::string& chan, std::string& who)
{
    // :nick!u@h JOIN :#chan  (your server prints JOIN :#chan)
    who = parsePrefixNick(line);
    size_t p = line.find(" JOIN ");
    if (p == std::string::npos)
        return false;

    std::string rest = trimCRLF(line.substr(p + 6));
    if (!rest.empty() && rest[0] == ':')
        rest = rest.substr(1);

    return rest == chan;
}

static bool parsePrivmsg(const std::string& line, std::string& who, std::string& target, std::string& text)
{
    who = parsePrefixNick(line);

    size_t cmd = line.find(" PRIVMSG ");
    if (cmd == std::string::npos)
        return false;

    size_t tStart = cmd + 9; // " PRIVMSG "
    size_t tEnd = line.find(' ', tStart);
    if (tEnd == std::string::npos)
        return false;
    target = line.substr(tStart, tEnd - tStart);

    size_t colon = line.find(" :", tEnd);
    if (colon == std::string::npos)
        return false;
    text = trimCRLF(line.substr(colon + 2));
    return true;
}

QuizBot::QuizBot(std::string h, int p, std::string pass) : socketFd(-1), host(h), port(p), password(pass), nick("QuizBot"), user("quizbot"), 
        active(false), gameStarted(false), playerCount(0)
{
    loadDB("bonus/quiz_db.txt");
    std::srand(std::time(NULL));
}

QuizBot::~QuizBot() {}

void QuizBot::loadDB(const std::string& file)
{
    std::ifstream in(file.c_str());
    std::string line;

    while (std::getline(in, line))
    {
        line = trimCRLF(line);
        if (line.empty())
            continue;

        std::stringstream ss(line);
        std::string country, capital;

        std::getline(ss, country, '|');
        std::getline(ss, capital);

        country = trimCRLF(country);
        capital = trimCRLF(capital);

        if (!country.empty() && !capital.empty())
            quizDB[country] = capital;
    }
}

void QuizBot::connectToServer()
{
    socketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFd < 0)
    {
        std::cerr << "socket() failed" << std::endl;
        return;
    }

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    server.sin_addr.s_addr = inet_addr(host.c_str());

    if (connect(socketFd, (sockaddr*)&server, sizeof(server)) < 0)
    {
        std::cerr << "Connection failed" << std::endl;
        return;
    }

    sendMsg("PASS " + password + POSTFIX);
    sendMsg("NICK " + nick + POSTFIX);
    sendMsg("USER " + user + " 0 * :Quiz Bot" + std::string(POSTFIX));
}

void QuizBot::sendMsg(const std::string& msg)
{
    // send all (blocking)
    size_t i = 0;
    while (i < msg.size())
    {
        size_t n = send(socketFd, msg.c_str() + i, msg.size() - i, 0);
        if (n <= 0)
            return;
        i += static_cast<size_t>(n);
    }
}

std::string QuizBot::startQuiz()
{
    if (quizDB.empty())
        return "No data";

    int i = std::rand() % quizDB.size();
    std::map<std::string, std::string>::iterator it = quizDB.begin();
    for (int j = 0; j < i; j++)
        it++;

    currentCountry = it->first;
    currentAnswer  = it->second;

    active = true;
    return "What is the capital of " + currentCountry + "?";
}

std::string QuizBot::checkAnswer(const std::string& who, const std::string& msg)
{
    if (!active)
        return "";

    std::string guess  = toLower(trimCRLF(msg));
    std::string answer = toLower(trimCRLF(currentAnswer));

    if (guess == answer)
    {
        active = false;
        return who + " is correct! " + currentCountry + " -> " + currentAnswer;
    }

    return who + " wrong answer. Try again.";
}


void QuizBot::run()
{
    const std::string channel = "#quizbot";

    connectToServer();

    bool joined = false;
    std::string inbuf;
    char buffer[2048];

    while (1)
    {
        size_t r = recv(socketFd, buffer, sizeof(buffer) - 1, 0);
        if (r <= 0)
            continue;

        buffer[r] = '\0';
        inbuf += buffer;

        // process each full IRC line
        size_t eol;
        while ((eol = inbuf.find("\r\n")) != std::string::npos)
        {
            std::string line = inbuf.substr(0, eol);
            inbuf.erase(0, eol + 2);

            if (line.empty())
                continue;

            std::cout << "RECV: " << line << std::endl;

            // Keep alive (important)
            if (isPing(line))
            {
                std::string token = parsePingToken(line);
                // simplest works: "PONG :token\r\n"
                sendMsg("PONG :" + token + POSTFIX);
                continue;
            }

            // Join after welcome
            if (!joined && isNumeric001For(line, nick))
            {
                sendMsg("JOIN " + channel + POSTFIX);
                joined = true;
                continue;
            }

            // When someone joins channel, welcome + ask question
            std::string whoJoined;
            if (isJoinToChan(line, channel, whoJoined))
            {
                if (!whoJoined.empty() && whoJoined != nick)
                {
                    playerCount++;

                    sendMsg("PRIVMSG " + channel + " :Welcome " + whoJoined + "! Answer the question in chat." + std::string(POSTFIX));

                    // Ask a question every time someone new joins (your requirement)
                    std::string question = startQuiz();
                    sendMsg("PRIVMSG " + channel + " :" + question + POSTFIX);

                    gameStarted = true;
                }
                continue;
            }

            // Handle channel PRIVMSG
            std::string who;
            std::string target;
            std::string text;
            if (parsePrivmsg(line, who, target, text))
            {
                if (target != channel)
                    continue;
                if (who.empty() || who == nick)
                    continue;
                if (!gameStarted)
                    continue;

                std::string reply = checkAnswer(who, text);

                // If quiz not active, reply will be empty -> do nothing
                if (!reply.empty())
                    sendMsg("PRIVMSG " + channel + " :" + reply + POSTFIX);

                // If answer was correct, active becomes false -> ask next question
                if (!active)
                {
                    std::string q = startQuiz();
                    sendMsg("PRIVMSG " + channel + " :" + q + POSTFIX);
                }
            }
        }
    }
}
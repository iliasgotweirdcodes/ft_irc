
#include "QuizBot.hpp"
#include"../includes/replies.hpp"


QuizBot::QuizBot(const std::string& h, int p, const std::string& pass)
: socketFd(-1), host(h), port(p), password(pass), nick("QuizBot"), user("quizbot"), inbuf(""), activeChannel(""), currentCountry(""), currentAnswer(""), active(false)
{
    std::srand(std::time(NULL));
    loadDB("bonus/quiz_db.txt");
}

QuizBot::~QuizBot()
{
    closeSocket();
}

void QuizBot::closeSocket()
{
    if (socketFd != -1)
    {
        close(socketFd);
        socketFd = -1;
    }
}


std::string QuizBot::trimCRLF(std::string s)
{
    while (!s.empty() && (s[s.size() - 1] == '\r' || s[s.size() - 1] == '\n'))
        s.erase(s.size() - 1);
    return s;
}

std::string QuizBot::toLower(std::string s)
{
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = (char)std::tolower((unsigned char)s[i]);
    return s;
}

std::string QuizBot::parsePrefixNick(const std::string& line)
{
    // :nick!user@host ...
    if (line.empty() || line[0] != ':')
        return "";
    size_t bang = line.find('!');
    if (bang == std::string::npos)
        return "";
    return line.substr(1, bang - 1);
}


bool QuizBot::isPing(const std::string& line)
{
    return line.compare(0, 4, "PING") == 0;
}

std::string QuizBot::parsePingToken(const std::string& line)
{
    // "PING :token" or "PING token"
    size_t sp = line.find(' ');
    if (sp == std::string::npos)
        return "";
    std::string tok = trimCRLF(line.substr(sp + 1));
    if (!tok.empty() && tok[0] == ':')
        tok.erase(0, 1);
    return tok;
}

bool QuizBot::isNumeric001For(const std::string& line, const std::string& n)
{
    return line.find(" 001 " + n + " ") != std::string::npos;
}

bool QuizBot::parsePrivmsg(const std::string& line, std::string& who, std::string& target, std::string& text)
{
    who = parsePrefixNick(line);

    size_t p = line.find(" PRIVMSG ");
    if (p == std::string::npos)
        return false;

    size_t tStart = p + 9;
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

bool QuizBot::parseInvite(const std::string& line, const std::string& myNick, std::string& whoInvited, std::string& channel)
{
    // Accept:
    // :a!a@127.0.0.1 INVITE QuizBot #ch
    // :a!a@127.0.0.1 INVITE QuizBot :#ch

    whoInvited = parsePrefixNick(line);

    size_t p = line.find(" INVITE ");
    if (p == std::string::npos)
        return false;

    size_t start = p + 8; // after " INVITE "
    size_t sp = line.find(' ', start);
    if (sp == std::string::npos)
        return false;

    std::string invitedNick = line.substr(start, sp - start);
    if (invitedNick != myNick)
        return false;

    size_t chanStart = std::string::npos;

    size_t colon = line.find(" :", sp);
    if (colon != std::string::npos)
        chanStart = colon + 2;
    else
        chanStart = sp + 1;

    channel = trimCRLF(line.substr(chanStart));
    if (!channel.empty() && channel[0] == ':')
        channel.erase(0, 1);

    return !channel.empty() && channel[0] == '#';
}

void QuizBot::loadDB(const std::string& file)
{
    std::ifstream in(file.c_str());
    if (!in.is_open())
    {
        std::cerr << "QuizBot: cannot open DB file: " << file << std::endl;
        return;
    }

    std::string line;
    while (std::getline(in, line))
    {
        line = trimCRLF(line);
        if (line.empty())
            continue;

        size_t sep = line.find('|');
        if (sep == std::string::npos)
            continue;

        std::string country = line.substr(0, sep);
        std::string capital = line.substr(sep + 1);

        country = trimCRLF(country);
        capital = trimCRLF(capital);

        if (!country.empty() && !capital.empty())
            quizDB[country] = capital;
    }
}

bool QuizBot::resolveHost(const std::string& host, in_addr& out)
{
    if (inet_aton(host.c_str(), &out))
        return true;

    hostent* h = gethostbyname(host.c_str());
    if (!h || !h->h_addr_list || !h->h_addr_list[0])
    {
        std::cerr << "QuizBot: cannot resolve host: " << host << std::endl;
        return false;
    }

    out = *reinterpret_cast<in_addr*>(h->h_addr_list[0]);
    return true;
}

void QuizBot::connectToServer()
{
    socketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFd < 0)
    {
        std::cerr << "socket() failed" << std::endl;
        socketFd = -1;
        return;
    }

    sockaddr_in server;
    std::memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    in_addr addr;
    if (!resolveHost(host, addr))
    {
        closeSocket();
        return;
    }
    server.sin_addr = addr;

    if (connect(socketFd, (sockaddr*)&server, sizeof(server)) < 0)
    {
        std::cerr << "Connection failed" << std::endl;
        closeSocket();
        return;
    }

    sendMsg("PASS " + password + POSTFIX);
    sendMsg("NICK " + nick + POSTFIX);
    sendMsg("USER " + user + " 0 * :Quiz Bot" + std::string(POSTFIX));
}

void QuizBot::sendMsg(const std::string& msg)
{
    if (socketFd < 0)
        return;

    size_t i= 0;
    while (i < msg.size())
    {
        ssize_t n = send(socketFd, msg.c_str() + i, msg.size() - i, 0);
        if (n <= 0)
            return;
        i+= (size_t)n;
    }
}

std::string QuizBot::startQuiz()
{
    if (quizDB.empty())
        return "No quiz data loaded.";

    int random = std::rand() % (int)quizDB.size();
    std::map<std::string, std::string>::iterator it = quizDB.begin();
    for (int i = 0; i < random; i++)
        it++;

    currentCountry = it->first;
    currentAnswer = it->second;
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
    return "";
}

void QuizBot::run()
{
    connectToServer();
    if (socketFd < 0)
        return;

    bool registered = false;
    char buffer[512];

    while (socketFd != -1)
    {
        ssize_t r = recv(socketFd, buffer, sizeof(buffer) - 1, 0);

        if (r == 0)
        {
            std::cerr << "QuizBot: server closed connection" << std::endl;
            closeSocket();
            break;
        }
        if (r < 0)
        {
            std::cerr << "QuizBot: recv() failed" << std::endl;
            closeSocket();
            break;
        }

        buffer[r] = '\0';
        inbuf += buffer;

        while (1)
        {
            size_t eol = inbuf.find("\r\n");
            if (eol == std::string::npos)
                break;

            std::string line = inbuf.substr(0, eol);
            inbuf.erase(0, eol + 2);

            if (line.empty())
                continue;

            std::cout << "RECV: " << line << std::endl;

            if (isPing(line))
            {
                std::string token = parsePingToken(line);
                sendMsg("PONG :" + token + POSTFIX);
                continue;
            }

            if (!registered && isNumeric001For(line, nick))
            {
                registered = true;
                continue;
            }

            std::string inviter;
            std::string chan;
            if (parseInvite(line, nick, inviter, chan))
            {
                sendMsg("JOIN " + chan + POSTFIX);

                channels.insert(chan);
                activeChannel = chan;

                std::string q = startQuiz();
                sendMsg("PRIVMSG " + chan + " :" + q + POSTFIX);
                continue;
            }

            std::string who;
            std::string target;
            std::string text;
            if (parsePrivmsg(line, who, target, text))
            {
                if (who.empty() || who == nick)
                    continue;

                if (!target.empty() && target[0] == '#')
                {
                    if (channels.find(target) == channels.end())
                        continue;

                    if (text == "!quiz start")
                    {
                        activeChannel = target;
                        std::string question = startQuiz();
                        sendMsg("PRIVMSG " + target + " :" + question + POSTFIX);
                        continue;
                    }

                    if (target == activeChannel)
                    {
                        std::string reply = checkAnswer(who, text);
                        if (!reply.empty())
                        {
                            sendMsg("PRIVMSG " + target + " :" + reply + POSTFIX);
                            std::string question = startQuiz();
                            sendMsg("PRIVMSG " + target + " :" + question + POSTFIX);
                        }
                    }
                }
            }
        }
    }
}

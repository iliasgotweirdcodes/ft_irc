#include <iostream>
#include "QuizBot.hpp"
#include "../includes/server.hpp"

int main()
{
    QuizBot bot("127.10.0.1", 8888, "pp");
    bot.run();
    // std::string msg;
    // std::string nick = "alice";

    // std::cout << "=== QuizBot Test ===" << std::endl;
    // std::cout << "Commands:" << std::endl;  
    // std::cout << "  !quiz start" << std::endl;
    // std::cout << "  or type answers directly" << std::endl;
    // std::cout << "====================" << std::endl;

    // while (1)
    // {
    //     std::cout << nick << " > ";
    //     std::getline(std::cin, msg);

    //     if (msg == "exit")
    //         break;

    //     std::string reply;

    //     // start quiz
    //     if (msg == "!quiz start")
    //         reply = bot.startQuiz();
    //     else
    //         reply = bot.checkAnswer(nick, msg);

    //     if (!reply.empty())
    //         std::cout << "BOT: " << reply << std::endl;
    //     else
    //         std::cout << "(no response)" << std::endl;
    // }

    return 0;
}
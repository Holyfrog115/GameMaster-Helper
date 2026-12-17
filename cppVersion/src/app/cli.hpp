#pragma once
#include "app/gamesession.hpp"
#include <functional>
#include <map>
#include <string>
#include <vector>

class CLI
{
public:
    using CommandHandler = std::function<std::string(const std::vector<std::string>&)>;

    struct CommandEntry
    {
        std::string usage;
        std::string description;
        CommandHandler handler;
    };

private:
    GameSession& m_session;
    std::map<std::string, CommandEntry> m_commands;
    bool m_running = false;

    void RegisterCommands();
    static std::vector<std::string> Tokenize(const std::string& line);
    std::string FormatHelp() const;

public:
    explicit CLI(GameSession& session);
    void Run();
};
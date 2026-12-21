#pragma once
#include "app/gamesession.hpp"
#include "common/utility.hpp"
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
    struct CaseInsensitiveLess
    {
        bool operator()(const std::string& a, const std::string& b) const
        {
            return LowerString(a) < LowerString(b);
        }
    };

    GameSession& m_session;
    std::map<std::string, CommandEntry, CaseInsensitiveLess> m_commands;
    bool m_running = false;
    std::map<std::string, std::string, CaseInsensitiveLess> m_aliases;

    void RegisterCommands();
    static std::vector<std::string> Tokenize(const std::string& line);
    std::string FormatHelp() const;
    void RegisterAlias(const std::string& alias, const std::string& target);
    static std::string Trim(const std::string& text);
    static bool IsCancelCommand(const std::string& text);
    static std::optional<std::string> PromptString(const std::string& label, const std::string& defaultValue = "",
                                                   bool allowEmpty = false);
    static std::optional<int> PromptInt(const std::string& label, std::optional<int> defaultValue, int minVal,
                                        int maxVal);
    static std::optional<double> PromptDouble(const std::string& label, std::optional<double> defaultValue,
                                              double minVal, double maxVal);

    std::string RunAddHeroDialog();
    std::string RunAddEnemyDialog();

public:
    explicit CLI(GameSession& session);
    void Run();
};
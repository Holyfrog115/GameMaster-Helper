#include "app/cli.hpp"
#include "common/consoleui.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "engine/encountergenerator.hpp"
#include "model/damagetype.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

CLI::CLI(GameSession& session)
    : m_session{session}
{
    RegisterCommands();
}

std::vector<std::string> CLI::Tokenize(const std::string& line)
{
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;

    for (char ch : line)
    {
        if (ch == '"')
        {
            inQuotes = !inQuotes;
            continue;
        }
        if (!inQuotes && (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'))
        {
            if (!current.empty())
            {
                tokens.push_back(current);
                current.clear();
            }
        }
        else
        {
            current += ch;
        }
    }

    if (inQuotes)
    {
        throw InvalidStatException("Незакрытая кавычка в строке команды.");
    }
    if (!current.empty())
    {
        tokens.push_back(current);
    }

    return tokens;
}

std::string CLI::FormatHelp() const
{
    auto formatAliases = [this](const std::string& targetKey)
    {
        std::string targetLower = LowerString(targetKey);
        std::string result;
        for (const auto& [alias, target] : m_aliases)
        {
            if (LowerString(target) == targetLower)
            {
                if (!result.empty())
                {
                    result += ", ";
                }
                result += alias;
            }
        }
        return result;
    };

    auto printGroup = [this, &formatAliases](std::ostringstream& oss, const std::string& title,
                                             std::initializer_list<const char*> keys)
    {
        oss << ui::Bold << ui::Cyan << "\n[" << title << "]" << ui::Reset << "\n";
        for (const char* key : keys)
        {
            if (auto it = m_commands.find(key); it != m_commands.end())
            {
                std::string aliases = formatAliases(key);
                oss << "  " << ui::Yellow << it->second.usage << ui::Reset;
                if (!aliases.empty())
                {
                    oss << ui::Dim << "  (сокращение: " << aliases << ")" << ui::Reset;
                }
                oss << "\n      " << it->second.description << "\n";
            }
        }
    };

    std::ostringstream oss;
    oss << ui::Bold << "Доступные команды ведущего игры:" << ui::Reset;

    printGroup(oss, "Отряд", {"loadDemo", "createParty", "addHero", "removeHero", "party", "revive"});
    printGroup(oss, "Подготовка боя",
               {"bestiary", "generateEncounter", "simulate", "enemies", "addEnemy", "addCustomEnemy", "removeEnemy",
                "clearEnemies"});
    printGroup(oss, "Бой",
               {"startBattle", "status", "abilities", "use", "nextTurn", "deathSave", "condition", "damage", "heal",
                "extremes", "log", "endBattle"});
    printGroup(oss, "Общее", {"help", "exit"});

    return oss.str();
}

void CLI::RegisterCommands()
{
    m_commands["help"] = CommandEntry{"help", "Показать список всех команд и формат аргументов",
                                      [this](const std::vector<std::string>&) { return FormatHelp(); }};

    m_commands["loadDemo"] =
        CommandEntry{"loadDemo", "Быстро создать готовый отряд из 3 героев для демонстрации",
                     [this](const std::vector<std::string>&) { return m_session.LoadDemoPreset(); }};

    m_commands["createParty"] =
        CommandEntry{"createParty <название>", "Создать новый отряд искателей приключений",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 2)
                         {
                             throw InvalidStatException("Использование: createParty <название>");
                         }
                         return m_session.CreateParty(args[1]);
                     }};

    m_commands["addHero"] = CommandEntry{
        "addHero <имя> <класс> <уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]", "Добавить персонажа игрока в отряд",
        [this](const std::vector<std::string>& args)
        {
            if (args.size() < 5)
            {
                throw InvalidStatException(
                    "Использование: addHero <имя> <класс> <уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]");
            }
            int level = std::stoi(args[3]);
            int maxHp = std::stoi(args[4]);
            int ac    = (args.size() >= 6) ? std::stoi(args[5]) : 12;

            if (args.size() >= 12)
            {
                return m_session.AddHero(args[1], args[2], level, maxHp, ac, std::stoi(args[6]), std::stoi(args[7]),
                                         std::stoi(args[8]), std::stoi(args[9]), std::stoi(args[10]),
                                         std::stoi(args[11]));
            }
            return m_session.AddHero(args[1], args[2], level, maxHp, ac);
        }};

    m_commands["removeHero"] =
        CommandEntry{"removeHero <имя>", "Удалить персонажа из отряда", [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 2)
                         {
                             throw InvalidStatException("Использование: removeHero <имя>");
                         }
                         return m_session.RemoveHero(args[1]);
                     }};

    m_commands["party"] = CommandEntry{"party", "Показать состав и состояние отряда",
                                       [this](const std::vector<std::string>&) { return m_session.GetPartySummary(); }};

    m_commands["bestiary"] =
        CommandEntry{"bestiary", "Показать каталог доступных противников в бестиарии",
                     [this](const std::vector<std::string>&) { return m_session.GetBestiarySummary(); }};

    m_commands["generateEncounter"] = CommandEntry{
        "generateEncounter <easy|medium|hard|deadly>", "Подобрать противников под силу отряда и оценить шанс победы",
        [this](const std::vector<std::string>& args)
        {
            if (args.size() < 2)
            {
                throw InvalidStatException("Использование: generateEncounter <easy|medium|hard|deadly>");
            }
            CombatDifficulty diff = ParseCombatDifficulty(args[1]);
            return m_session.GenerateEncounter(diff);
        }};

    m_commands["simulate"] =
        CommandEntry{"simulate", "Повторно запустить симуляцию боя для текущего состава противников",
                     [this](const std::vector<std::string>&) { return m_session.SimulateEncounter(); }};

    m_commands["addEnemy"] =
        CommandEntry{"addEnemy <ключ_бестиария> [имя] [инициатива]",
                     "Добавить противника из бестиария в подготовку или как подкрепление в активный бой",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 2)
                         {
                             throw InvalidStatException("Использование: addEnemy <ключ_бестиария> [имя] [инициатива]");
                         }
                         std::string customName = (args.size() >= 3) ? args[2] : "";
                         int customInit         = (args.size() >= 4) ? std::stoi(args[3]) : -1;
                         return m_session.AddEnemyFromBestiary(LowerString(args[1]), customName, customInit);
                     }};

    m_commands["startBattle"] = CommandEntry{"startBattle [название_битвы]", "Начать пошаговое боевое столкновение",
                                             [this](const std::vector<std::string>& args)
                                             {
                                                 std::string title =
                                                     (args.size() >= 2) ? args[1] : "Боевое столкновение";
                                                 return m_session.StartBattle(title);
                                             }};

    m_commands["status"] =
        CommandEntry{"status", "Показать очередь инициативы и текущее состояние участников",
                     [this](const std::vector<std::string>&) { return m_session.GetBattleStatus(); }};

    m_commands["abilities"] =
        CommandEntry{"abilities", "Показать список способностей текущего активного существа",
                     [this](const std::vector<std::string>&) { return m_session.GetCurrentActorAbilities(); }};

    m_commands["use"] =
        CommandEntry{"use <номер_способности> <номер_или_имя_цели>",
                     "Применить способность активного существа на цель (по номеру из status или по имени)",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 3)
                         {
                             throw InvalidStatException("Использование: use <номер_способности> <номер_или_имя_цели>");
                         }
                         std::size_t idx = static_cast<std::size_t>(std::stoul(args[1]));
                         return m_session.UseCurrentActorAbility(idx, args[2]);
                     }};

    m_commands["deathSave"] =
        CommandEntry{"deathSave", "Совершить спасбросок от смерти для активного персонажа с 0 HP",
                     [this](const std::vector<std::string>&) { return m_session.RollCurrentActorDeathSave(); }};

    m_commands["condition"] = CommandEntry{
        "condition <номер_или_имя_цели> <название> <раунды> [блокирует_действия: 0|1]",
        "Наложить временное состояние на участника боя", [this](const std::vector<std::string>& args)
        {
            if (args.size() < 4)
            {
                throw InvalidStatException(
                    "Использование: condition <номер_или_имя_цели> <название> <раунды> [блокирует_действия: 0|1]");
            }
            int rounds   = std::stoi(args[3]);
            bool blocked = (args.size() >= 5) ? (std::stoi(args[4]) != 0) : false;
            return m_session.ApplyCondition(args[1], args[2], rounds, blocked);
        }};

    m_commands["nextTurn"] = CommandEntry{"nextTurn", "Завершить ход текущего существа и передать ход следующему",
                                          [this](const std::vector<std::string>&) { return m_session.NextTurn(); }};

    m_commands["extremes"] =
        CommandEntry{"extremes", "Показать участников с минимальным и максимальным текущим здоровьем",
                     [this](const std::vector<std::string>&) { return m_session.GetBattleExtremes(); }};

    m_commands["log"] = CommandEntry{"log", "Показать журнал последних событий боя",
                                     [this](const std::vector<std::string>&) { return m_session.GetCombatLog(); }};

    m_commands["revive"] =
        CommandEntry{"revive [имя_персонажа]", "Воскресить конкретного персонажа или весь отряд (по умолчанию 1 HP)",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() >= 2)
                         {
                             return m_session.ReviveHero(args[1], 1);
                         }
                         return m_session.ReviveAll(1);
                     }};

    m_commands["endBattle"] = CommandEntry{"endBattle", "Принудительно завершить текущее боевое столкновение",
                                           [this](const std::vector<std::string>&) { return m_session.EndBattle(); }};

    m_commands["exit"] = CommandEntry{"exit", "Выйти из программы", [this](const std::vector<std::string>&)
                                      {
                                          m_running = false;
                                          return "Завершение работы помощника ведущего игры.";
                                      }};

    m_commands["enemies"] =
        CommandEntry{"enemies", "Показать текущий список подготовленных противников",
                     [this](const std::vector<std::string>&) { return m_session.GetPreparedEnemiesSummary(); }};

    m_commands["addCustomEnemy"] =
        CommandEntry{"addCustomEnemy <имя> <максHP> <КЗ> <CR> <XP> [тип] [кости_урона] [тип_урона] [инициатива]",
                     "Создать и добавить произвольного противника в подготовку или в активный бой",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 6)
                         {
                             throw InvalidStatException("Использование: addCustomEnemy <имя> <максHP> <КЗ> <CR> <XP> "
                                                        "[тип] [кости_урона] [тип_урона] [инициатива]");
                         }
                         int maxHp          = std::stoi(args[2]);
                         int ac             = std::stoi(args[3]);
                         double cr          = std::stod(args[4]);
                         int xp             = std::stoi(args[5]);
                         std::string type   = (args.size() >= 7) ? args[6] : "Монстр";
                         std::string dice   = (args.size() >= 8) ? args[7] : "1d8";
                         DamageType dmgType = (args.size() >= 9) ? ParseDamageType(args[8]) : DamageType::Slashing;
                         int customInit     = (args.size() >= 10) ? std::stoi(args[9]) : -1;

                         return m_session.AddCustomEnemy(args[1], maxHp, ac, cr, xp, type, dice, dmgType, customInit);
                     }};

    m_commands["removeEnemy"] =
        CommandEntry{"removeEnemy <имя>", "Удалить одного противника из списка подготовки перед боем",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 2)
                         {
                             throw InvalidStatException("Использование: removeEnemy <имя>");
                         }
                         return m_session.RemovePreparedEnemy(args[1]);
                     }};

    m_commands["clearEnemies"] =
        CommandEntry{"clearEnemies", "Полностью очистить список подготовленных противников",
                     [this](const std::vector<std::string>&) { return m_session.ClearPreparedEnemies(); }};

    m_commands["damage"] = CommandEntry{
        "damage <номер_или_имя_цели> <урон> [тип_урона]",
        "Нанести прямой урон цели от лица ведущего (в бою или вне боя)", [this](const std::vector<std::string>& args)
        {
            if (args.size() < 3)
            {
                throw InvalidStatException("Использование: damage <номер_или_имя_цели> <урон> [тип_урона]");
            }
            int amount         = std::stoi(args[2]);
            DamageType dmgType = (args.size() >= 4) ? ParseDamageType(args[3]) : DamageType::Bludgeoning;
            return m_session.ApplyDirectDamage(args[1], amount, dmgType);
        }};

    m_commands["heal"] =
        CommandEntry{"heal <номер_или_имя_цели> <значение>", "Исцелить цель от лица ведущего (в бою или вне боя)",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() < 3)
                         {
                             throw InvalidStatException("Использование: heal <номер_или_имя_цели> <значение>");
                         }
                         int amount = std::stoi(args[2]);
                         return m_session.ApplyDirectHeal(args[1], amount);
                     }};

    // В конце CLI::RegisterCommands():
    RegisterAlias("s", "status");
    RegisterAlias("a", "abilities");
    RegisterAlias("u", "use");
    RegisterAlias("n", "nextTurn");
    RegisterAlias("d", "damage");
    RegisterAlias("h", "heal");
    RegisterAlias("ds", "deathSave");
    RegisterAlias("sb", "startBattle");
    RegisterAlias("eb", "endBattle");
    RegisterAlias("ge", "generateEncounter");
    RegisterAlias("p", "party");
    RegisterAlias("e", "enemies");
    RegisterAlias("q", "exit");
}

void CLI::RegisterAlias(const std::string& alias, const std::string& target)
{
    m_aliases[alias] = target;
}

void CLI::Run()
{
    m_running = true;
    std::cout << "--- Помощник ведущего игры ---\n";
    std::cout << "Введите \"help\" для просмотра команд или \"loadDemo\" для быстрого старта.\n\n";

    std::string line;
    while (m_running)
    {
        std::cout << m_session.GetPrompt();
        if (!std::getline(std::cin, line))
        {
            break;
        }

        try
        {
            std::vector<std::string> tokens = Tokenize(line);
            if (tokens.empty())
            {
                continue;
            }

            std::string cmdName = tokens[0];
            if (auto aliasIt = m_aliases.find(cmdName); aliasIt != m_aliases.end())
            {
                cmdName = aliasIt->second;
            }

            auto it = m_commands.find(cmdName);
            if (it == m_commands.end())
            {
                std::cout << ui::Red << "Неизвестная команда: \"" << tokens[0] << "\". Введите \"help\"." << ui::Reset
                          << "\n\n";
                continue;
            }

            std::string output = it->second.handler(tokens);
            if (!output.empty())
            {
                std::cout << output << "\n\n";
            }
        }
        catch (const GameRuleException& ex)
        {
            std::cout << "[Нарушение правила] " << ex.what() << "\n\n";
        }
        catch (const InvalidStatException& ex)
        {
            std::cout << "[Ошибка параметров] " << ex.what() << "\n\n";
        }
        catch (const std::invalid_argument&)
        {
            std::cout << "[Ошибка ввода] Ожидалось числовое значение аргумента.\n\n";
        }
        catch (const std::out_of_range&)
        {
            std::cout << "[Ошибка ввода] Числовое значение выходит за допустимые пределы.\n\n";
        }
        catch (const std::exception& ex)
        {
            std::cout << "[Ошибка] " << ex.what() << "\n\n";
        }
    }
}
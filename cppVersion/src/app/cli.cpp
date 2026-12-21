#include "app/cli.hpp"
#include "common/consoleui.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "engine/encountergenerator.hpp"
#include "model/damagetype.hpp"
#include <iostream>
#include <optional>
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

    printGroup(oss, "Отряд", {"loadDemo", "createParty", "addHero", "removeHero", "clearParty", "party", "revive"});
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

    m_commands["addHero"] =
        CommandEntry{"addHero <имя> <класс> <уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]",
                     "Добавить персонажа игрока в отряд (без аргументов - пошаговый диалог)",
                     [this](const std::vector<std::string>& args)
                     {
                         if (args.size() == 1)
                         {
                             return RunAddHeroDialog();
                         }
                         if (args.size() < 5)
                         {
                             throw InvalidStatException("Использование: addHero (диалог) или addHero <имя> <класс> "
                                                        "<уровень> <максHP> [КЗ] [СИЛ ЛОВ ТЕЛ ИНТ МУД ХАР]");
                         }
                         int level = std::stoi(args[3]);
                         int maxHp = std::stoi(args[4]);
                         int ac    = (args.size() >= 6) ? std::stoi(args[5]) : 12;

                         if (args.size() >= 12)
                         {
                             return m_session.AddHero(args[1], args[2], level, maxHp, ac, std::stoi(args[6]),
                                                      std::stoi(args[7]), std::stoi(args[8]), std::stoi(args[9]),
                                                      std::stoi(args[10]), std::stoi(args[11]));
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

    m_commands["clearParty"] = CommandEntry{"clearParty", "Полностью очистить состав текущего отряда игроков",
                                            [this](const std::vector<std::string>&) { return m_session.ClearParty(); }};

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

    m_commands["addEnemy"] = CommandEntry{
        "addEnemy [ключ_бестиария] [имя] [инициатива]",
        "Без аргументов — создать врага в бестиарии (диалог); с ключом - добавить врага из бестиария в бой",
        [this](const std::vector<std::string>& args)
        {
            if (args.size() == 1)
            {
                return RunAddEnemyDialog();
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
    RegisterAlias("cp", "clearParty");
    RegisterAlias("ce", "clearEnemies");
    RegisterAlias("b", "bestiary");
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

std::string CLI::Trim(const std::string& text)
{
    std::size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
    {
        return "";
    }
    std::size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

bool CLI::IsCancelCommand(const std::string& text)
{
    std::string lowered = LowerString(text);
    return lowered == "отмена" || lowered == "cancel";
}

std::optional<std::string> CLI::PromptString(const std::string& label, const std::string& defaultValue, bool allowEmpty)
{
    while (true)
    {
        std::cout << "  " << label;
        if (!defaultValue.empty())
        {
            std::cout << ui::Dim << " [по умолчанию: " << defaultValue << "]" << ui::Reset;
        }
        else if (allowEmpty)
        {
            std::cout << ui::Dim << " [Enter - пропустить]" << ui::Reset;
        }
        std::cout << ": ";

        std::string line;
        if (!std::getline(std::cin, line))
        {
            return std::nullopt;
        }

        std::string value = Trim(line);
        if (IsCancelCommand(value))
        {
            return std::nullopt;
        }
        if (value.empty())
        {
            if (!defaultValue.empty())
            {
                return defaultValue;
            }
            if (allowEmpty)
            {
                return "";
            }
            std::cout << ui::Red << "  Поле не может быть пустым." << ui::Reset << "\n";
            continue;
        }
        return value;
    }
}

std::optional<int> CLI::PromptInt(const std::string& label, std::optional<int> defaultValue, int minVal, int maxVal)
{
    while (true)
    {
        std::cout << "  " << label;
        if (defaultValue.has_value())
        {
            std::cout << ui::Dim << " [по умолчанию: " << *defaultValue << "]" << ui::Reset;
        }
        std::cout << ": ";

        std::string line;
        if (!std::getline(std::cin, line))
        {
            return std::nullopt;
        }

        std::string value = Trim(line);
        if (IsCancelCommand(value))
        {
            return std::nullopt;
        }
        if (value.empty() && defaultValue.has_value())
        {
            return *defaultValue;
        }

        try
        {
            std::size_t pos = 0;
            int parsed      = std::stoi(value, &pos);
            if (pos != value.size())
            {
                throw std::invalid_argument("trailing");
            }
            if (parsed < minVal || parsed > maxVal)
            {
                std::cout << ui::Red << "  Введите число от " << minVal << " до " << maxVal << "." << ui::Reset << "\n";
                continue;
            }
            return parsed;
        }
        catch (const std::exception&)
        {
            std::cout << ui::Red << "  Ожидалось целое число." << ui::Reset << "\n";
        }
    }
}

std::optional<double> CLI::PromptDouble(const std::string& label, std::optional<double> defaultValue, double minVal,
                                        double maxVal)
{
    while (true)
    {
        std::cout << "  " << label;
        if (defaultValue.has_value())
        {
            std::cout << ui::Dim << " [по умолчанию: " << *defaultValue << "]" << ui::Reset;
        }
        std::cout << ": ";

        std::string line;
        if (!std::getline(std::cin, line))
        {
            return std::nullopt;
        }

        std::string value = Trim(line);
        if (IsCancelCommand(value))
        {
            return std::nullopt;
        }
        if (value.empty() && defaultValue.has_value())
        {
            return *defaultValue;
        }

        try
        {
            std::size_t pos = 0;
            double parsed   = std::stod(value, &pos);
            if (pos != value.size())
            {
                throw std::invalid_argument("trailing");
            }
            if (parsed < minVal || parsed > maxVal)
            {
                std::cout << ui::Red << "  Введите число от " << minVal << " до " << maxVal << "." << ui::Reset << "\n";
                continue;
            }
            return parsed;
        }
        catch (const std::exception&)
        {
            std::cout << ui::Red << "  Ожидалось число (например, 0.5 или 2)." << ui::Reset << "\n";
        }
    }
}

std::string CLI::RunAddHeroDialog()
{
    if (m_session.IsBattleActive())
    {
        throw GameRuleException("Нельзя изменять состав отряда во время активного боя.");
    }

    std::cout << ui::Bold << ui::Cyan << "\n=== Создание персонажа игрока ===" << ui::Reset << ui::Dim
              << " (введите \"отмена\" для выхода)\n"
              << ui::Reset;

    auto name = PromptString("Имя персонажа");
    if (!name)
    {
        return "Создание персонажа отменено.";
    }

    auto heroClass = PromptString("Класс (Воин / Варвар / Жрец / Маг / Плут)", "Воин");
    if (!heroClass)
    {
        return "Создание персонажа отменено.";
    }

    auto level = PromptInt("Уровень (1–20)", 1, 1, 20);
    if (!level)
    {
        return "Создание персонажа отменено.";
    }

    auto maxHp = PromptInt("Максимальное здоровье (HP)", 12, 1, 999);
    if (!maxHp)
    {
        return "Создание персонажа отменено.";
    }

    auto ac = PromptInt("Класс защиты (КЗ)", 12, 1, 30);
    if (!ac)
    {
        return "Создание персонажа отменено.";
    }

    auto customStats = PromptString("Задать характеристики вручную? (y/n)", "n");
    if (!customStats)
    {
        return "Создание персонажа отменено.";
    }

    std::string ans = LowerString(*customStats);
    if (ans == "д" || ans == "да" || ans == "y" || ans == "yes")
    {
        auto str   = PromptInt("Сила (СИЛ, 1–20)", 12, 1, 20);
        auto dex   = str ? PromptInt("Ловкость (ЛОВ, 1–20)", 12, 1, 20) : std::nullopt;
        auto con   = dex ? PromptInt("Телосложение (ТЕЛ, 1–20)", 12, 1, 20) : std::nullopt;
        auto intel = con ? PromptInt("Интеллект (ИНТ, 1–20)", 10, 1, 20) : std::nullopt;
        auto wis   = intel ? PromptInt("Мудрость (МУД, 1–20)", 10, 1, 20) : std::nullopt;
        auto cha   = wis ? PromptInt("Харизма (ХАР, 1–20)", 10, 1, 20) : std::nullopt;

        if (!cha)
        {
            return "Создание персонажа отменено.";
        }
        return m_session.AddHero(*name, *heroClass, *level, *maxHp, *ac, *str, *dex, *con, *intel, *wis, *cha);
    }

    return m_session.AddHero(*name, *heroClass, *level, *maxHp, *ac);
}

std::string CLI::RunAddEnemyDialog()
{
    std::cout << ui::Bold << ui::Cyan << "\n=== Создание противника и добавление в бестиарий ===" << ui::Reset
              << ui::Dim << " (введите \"отмена\" для выхода)\n"
              << ui::Reset;

    std::string key;
    while (true)
    {
        auto inputKey = PromptString("Ключ для бестиария (латиницей, например, dark_knight)");
        if (!inputKey)
        {
            return "Создание противника отменено.";
        }
        std::string normalized = LowerString(*inputKey);
        if (m_session.HasBestiaryKey(normalized))
        {
            std::cout << ui::Red << "  Ключ \"" << normalized << "\" уже занят. Выберите другой." << ui::Reset << "\n";
            continue;
        }
        key = normalized;
        break;
    }

    auto name = PromptString("Название существа (например, Темный рыцарь)");
    if (!name)
    {
        return "Создание противника отменено.";
    }

    auto type  = PromptString("Тип существа (Гуманоид / Нежить / Зверь / Монстр / ...)", "Монстр");
    auto maxHp = type ? PromptInt("Максимальное здоровье (HP)", 25, 1, 2000) : std::nullopt;
    auto ac    = maxHp ? PromptInt("Класс защиты (КЗ)", 13, 1, 30) : std::nullopt;
    auto cr    = ac ? PromptDouble("Уровень опасности (CR)", 1.0, 0.0, 30.0) : std::nullopt;
    auto xp    = cr ? PromptInt("Награда в опыте (XP)", 200, 0, 100000) : std::nullopt;
    if (!xp)
    {
        return "Создание противника отменено.";
    }

    auto attackName = PromptString("Название основной атаки", "Удар");
    if (!attackName)
    {
        return "Создание противника отменено.";
    }

    std::string attackDice;
    while (true)
    {
        auto inputDice = PromptString("Кости урона (например, 1d8 или 2d6+3)", "1d8");
        if (!inputDice)
        {
            return "Создание противника отменено.";
        }
        try
        {
            RollDiceFormula(*inputDice);
            attackDice = *inputDice;
            break;
        }
        catch (const InvalidStatException& ex)
        {
            std::cout << ui::Red << "  " << ex.what() << ui::Reset << "\n";
        }
    }

    DamageType dmgType = DamageType::Slashing;
    while (true)
    {
        auto rawType = PromptString("Тип урона (рубящий / колющий / дробящий / огонь / холод / ...)", "рубящий");
        if (!rawType)
        {
            return "Создание противника отменено.";
        }
        try
        {
            dmgType = ParseDamageType(*rawType);
            break;
        }
        catch (const InvalidStatException& ex)
        {
            std::cout << ui::Red << "  " << ex.what() << ui::Reset << "\n";
        }
    }

    auto attackStat = PromptString("Характеристика атаки (str / dex / con / int / wis / cha)", "str");
    if (!attackStat)
    {
        return "Создание противника отменено.";
    }

    int str = 10, dex = 10, con = 10, intel = 10, wis = 10, cha = 10;
    auto customStats = PromptString("Задать характеристики вручную? (y/n)", "n");
    if (!customStats)
    {
        return "Создание противника отменено.";
    }

    std::string statsAns = LowerString(*customStats);
    if (statsAns == "д" || statsAns == "да" || statsAns == "y" || statsAns == "yes")
    {
        auto s = PromptInt("Сила (СИЛ, 1–20)", 10, 1, 20);
        auto d = s ? PromptInt("Ловкость (ЛОВ, 1–20)", 10, 1, 20) : std::nullopt;
        auto c = d ? PromptInt("Телосложение (ТЕЛ, 1–20)", 10, 1, 20) : std::nullopt;
        auto i = c ? PromptInt("Интеллект (ИНТ, 1–20)", 10, 1, 20) : std::nullopt;
        auto w = i ? PromptInt("Мудрость (МУД, 1–20)", 10, 1, 20) : std::nullopt;
        auto h = w ? PromptInt("Харизма (ХАР, 1–20)", 10, 1, 20) : std::nullopt;
        if (!h)
        {
            return "Создание противника отменено.";
        }
        str   = *s;
        dex   = *d;
        con   = *c;
        intel = *i;
        wis   = *w;
        cha   = *h;
    }

    std::string result =
        m_session.RegisterBestiaryEnemy(key, *name, *type, *maxHp, *ac, *cr, *xp, *attackName, attackDice, dmgType,
                                        LowerString(*attackStat), str, dex, con, intel, wis, cha);

    auto spawnNow = PromptString("Добавить этого противника сразу в текущее столкновение? (y/n)", "n");
    if (spawnNow)
    {
        std::string spawnAns = LowerString(*spawnNow);
        if (spawnAns == "д" || spawnAns == "да" || spawnAns == "y" || spawnAns == "yes")
        {
            result += "\n" + m_session.AddEnemyFromBestiary(key);
        }
    }

    return result;
}
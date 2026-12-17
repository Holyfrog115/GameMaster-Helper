#include "gamesession.hpp"
#include "ability.hpp"
#include "condition.hpp"
#include "damagetype.hpp"
#include "exceptions.hpp"
#include "immunitydp.hpp"
#include "resistancedp.hpp"
#include "utility.hpp"
#include "vulnerabilitydp.hpp"
#include <algorithm>
#include <iomanip>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

GameSession::GameSession()
    : m_party{"Отряд искателей приключений"}
    , m_tracker{"Боевое столкновение", 30}
    , m_encounterGenerator{500}
{
    InitializeDefaultBestiary();
}

void GameSession::InitializeDefaultBestiary()
{
    auto goblin = std::make_unique<EnemyCreature>(8, 14, 10, 10, 8, 8, "Гоблин", 7, 0.25, 50, "Гуманоид", 13);
    goblin->AddAbility(std::make_shared<AttackAbility>("Ятаган", "1d6", DamageType::Slashing, "dex", true));
    goblin->AddAbility(std::make_shared<AttackAbility>("Короткий лук", "1d6", DamageType::Piercing, "dex", true));
    m_bestiary.Register("goblin", std::move(goblin));

    auto skeleton = std::make_unique<EnemyCreature>(10, 14, 15, 6, 8, 5, "Скелет", 13, 0.25, 50, "Нежить", 13);
    skeleton->SetDamagePolicy(DamageType::Bludgeoning, std::make_shared<VulnerabilityDamagePolicy>());
    skeleton->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    skeleton->AddAbility(std::make_shared<AttackAbility>("Короткий меч", "1d6", DamageType::Piercing, "dex", true));
    m_bestiary.Register("skeleton", std::move(skeleton));

    auto orc = std::make_unique<EnemyCreature>(16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид", 13);
    orc->AddAbility(std::make_shared<AttackAbility>("Секира", "1d12", DamageType::Slashing, "str", true));
    m_bestiary.Register("orc", std::move(orc));

    auto wolf = std::make_unique<EnemyCreature>(17, 15, 15, 3, 12, 7, "Лютый волк", 37, 1.0, 200, "Зверь", 14);
    wolf->AddAbility(std::make_shared<AttackAbility>("Укус", "2d6", DamageType::Piercing, "str", true,
                                                     Condition{"Сбит с ног (оглушение)", 1, true}));
    m_bestiary.Register("wolf", std::move(wolf));

    auto ogre = std::make_unique<EnemyCreature>(19, 8, 16, 5, 7, 7, "Огр", 59, 2.0, 450, "Великан", 11);
    ogre->AddAbility(std::make_shared<AttackAbility>("Палица", "2d8", DamageType::Bludgeoning, "str", true));
    m_bestiary.Register("ogre", std::move(ogre));

    auto elemental =
        std::make_unique<EnemyCreature>(10, 17, 16, 6, 10, 7, "Огненный элементаль", 102, 5.0, 1800, "Элементаль", 13);
    elemental->SetDamagePolicy(DamageType::Fire, std::make_shared<ImmunityDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Slashing, std::make_shared<ResistanceDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Piercing, std::make_shared<ResistanceDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Bludgeoning, std::make_shared<ResistanceDamagePolicy>());
    elemental->AddAbility(std::make_shared<AttackAbility>("Касание пламени", "2d6", DamageType::Fire, "dex", true));
    m_bestiary.Register("elemental", std::move(elemental));
}

void GameSession::AssignDefaultHeroAbilities(PlayerCharacter& hero)
{
    std::string cls = LowerString(hero.GetClass());
    if (cls == "воин" || cls == "fighter")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Длинный меч", "1d8", DamageType::Slashing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Тяжёлый арбалет", "1d10", DamageType::Piercing, "dex", true));
    }
    else if (cls == "варвар" || cls == "barbarian")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Двуручный топор", "1d12", DamageType::Slashing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Оглушающий удар", "1d6", DamageType::Bludgeoning, "str", true,
                                                        Condition{"Оглушён", 1, true}));
    }
    else if (cls == "жрец" || cls == "cleric")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Священное пламя", "1d8", DamageType::Radiant, "wis", "dex",
                                                        false, std::nullopt, false));
        hero.AddAbility(std::make_shared<HealAbility>("Лечащее слово", "1d8", "wis", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Булава", "1d6", DamageType::Bludgeoning, "str", true));
    }
    else if (cls == "маг" || cls == "волшебник" || cls == "wizard")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Огненный снаряд", "1d10", DamageType::Fire, "int", false,
                                                        std::nullopt, false));
        hero.AddAbility(std::make_shared<AttackAbility>("Огненный шар", "4d6", DamageType::Fire, "int", "dex", true,
                                                        std::nullopt, true));
    }
    else if (cls == "плут" || cls == "rogue")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Рапира", "2d6", DamageType::Piercing, "dex", true));
    }
    else
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Атака оружием", "1d8", DamageType::Slashing, "str", true));
    }
}

std::string GameSession::LoadDemoPreset()
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя загружать демо-отряд во время активного боя.");
    }

    m_party = Party{"Демо-герои"};
    m_preparedEnemies.clear();
    m_pendingRewards.clear();

    auto h1 = std::make_shared<PlayerCharacter>(16, 12, 14, 10, 11, 12, "Робослав II", 3, 28, "Воин", 16);
    AssignDefaultHeroAbilities(*h1);

    auto h2 = std::make_shared<PlayerCharacter>(17, 13, 16, 8, 10, 9, "Иван-Джон-Пьер", 3, 35, "Варвар", 14);
    AssignDefaultHeroAbilities(*h2);

    auto h3 = std::make_shared<PlayerCharacter>(10, 12, 13, 12, 16, 14, "Нилбог", 3, 24, "Жрец", 15);
    AssignDefaultHeroAbilities(*h3);

    m_party.AddCharacter({h1, h2, h3});

    std::ostringstream oss;
    oss << "Демонстрационный отряд загружен.\n" << m_party.FormatParty();
    return oss.str();
}

std::string GameSession::CreateParty(const std::string& name)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя пересоздавать отряд во время активного боя.");
    }
    if (name.empty())
    {
        throw InvalidStatException("Название отряда не может быть пустым.");
    }

    m_party = Party{name};
    return "Создан новый отряд: \"" + m_party.GetName() + "\".";
}

std::string GameSession::AddHero(const std::string& name, const std::string& characterClass, int level, int maxHp,
                                 int armorClass, int str, int dex, int con, int intel, int wis, int cha)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя изменять состав отряда во время активного боя.");
    }

    auto hero = std::make_shared<PlayerCharacter>(str, dex, con, intel, wis, cha, name, level, maxHp, characterClass,
                                                  armorClass);
    AssignDefaultHeroAbilities(*hero);
    m_party.AddCharacter(hero);

    return "В отряд \"" + m_party.GetName() + "\" добавлен: " + hero->Describe();
}

std::string GameSession::RemoveHero(const std::string& name)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя удалять персонажей из отряда во время активного боя.");
    }
    if (!m_party.RemoveCharacterByName(name))
    {
        throw GameRuleException("Персонаж \"" + name + "\" не найден в отряде.");
    }
    return "Персонаж \"" + name + "\" удалён из отряда.";
}

std::string GameSession::ReviveHero(const std::string& name, int hp)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Воскрешение через команду доступно вне боя (в бою используйте исцеление).");
    }
    if (!m_party.ReviveMember(name, hp))
    {
        throw GameRuleException("Персонаж \"" + name + "\" не найден в отряде.");
    }
    return "Персонаж \"" + name + "\" воскрешён (" + std::to_string(hp) + " HP).";
}

std::string GameSession::ReviveAll(int hp)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Массовое воскрешение доступно вне боя.");
    }
    if (m_party.IsEmpty())
    {
        throw GameRuleException("Отряд пуст.");
    }
    m_party.ReviveAll(hp);
    return "Все павшие персонажи отряда \"" + m_party.GetName() + "\" воскрешены (" + std::to_string(hp) + " HP).";
}

std::string GameSession::GetPartySummary() const
{
    return m_party.FormatParty();
}

std::string GameSession::GetBestiarySummary() const
{
    return m_bestiary.FormatCatalog();
}

std::string GameSession::GenerateEncounter(CombatDifficulty difficulty)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя генерировать новое столкновение во время активного боя.");
    }

    m_preparedEnemies = m_encounterGenerator.GenerateEncounter(m_party, m_bestiary, difficulty);
    double winChance  = m_encounterGenerator.SimulateCombat(m_party, m_preparedEnemies);

    std::ostringstream oss;
    oss << "Подобрана группа противников (сложность: " << CombatDifficultyToString(difficulty) << "):\n";
    for (std::size_t i = 0; i < m_preparedEnemies.size(); ++i)
    {
        oss << "  " << (i + 1) << ". " << m_preparedEnemies[i]->Describe() << "\n";
    }
    oss << "Расчётный шанс победы отряда (" << m_encounterGenerator.GetSimulations() << " симуляций): " << std::fixed
        << std::setprecision(1) << winChance << "%";

    return oss.str();
}

std::string GameSession::SimulateEncounter() const
{
    if (m_party.IsEmpty())
    {
        throw GameRuleException("Отряд персонажей пуст.");
    }
    if (m_preparedEnemies.empty())
    {
        throw GameRuleException("Группа противников ещё не подобрана.");
    }

    double winChance = m_encounterGenerator.SimulateCombat(m_party, m_preparedEnemies);
    std::ostringstream oss;
    oss << "Результат симуляции (" << m_encounterGenerator.GetSimulations() << " боёв): шанс победы отряда \""
        << m_party.GetName() << "\" составляет " << std::fixed << std::setprecision(1) << winChance << "%.";
    return oss.str();
}

std::string GameSession::AddEnemyFromBestiary(const std::string& key, const std::string& customName,
                                              int customInitiative)
{
    std::unique_ptr<BaseCreature> spawned =
        customName.empty() ? m_bestiary.Spawn(key) : m_bestiary.Spawn(key, customName);
    auto* rawEnemy = dynamic_cast<EnemyCreature*>(spawned.get());
    if (rawEnemy == nullptr)
    {
        throw GameRuleException("Шаблон \"" + key + "\" не является вражеским существом.");
    }
    spawned.release();
    std::shared_ptr<EnemyCreature> enemyPtr(rawEnemy);

    if (m_tracker.IsActive())
    {
        int init = (customInitiative >= 0) ? customInitiative : enemyPtr->RollInitiative();
        m_tracker.Add(enemyPtr, init);
        return "Подкрепление вступило в бой: " + enemyPtr->Describe() + " [Инициатива " + std::to_string(init) + "]";
    }

    m_preparedEnemies.push_back(enemyPtr);
    return "В список противников добавлен: " + enemyPtr->Describe();
}

std::string GameSession::GetPreparedEnemiesSummary() const
{
    if (m_preparedEnemies.empty())
    {
        return "Группа противников не сформирована.";
    }

    std::ostringstream oss;
    oss << "Подготовленные противники (" << m_preparedEnemies.size() << "):\n";
    for (std::size_t i = 0; i < m_preparedEnemies.size(); ++i)
    {
        oss << "  " << (i + 1) << ". " << m_preparedEnemies[i]->Describe() << "\n";
    }
    return oss.str();
}

std::string GameSession::StartBattle(const std::string& encounterName)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Бой уже запущен.");
    }
    if (m_party.IsEmpty())
    {
        throw GameRuleException("Невозможно начать бой: в отряде нет персонажей.");
    }
    if (m_party.IsDefeated())
    {
        throw GameRuleException(
            "Невозможно начать бой: все персонажи отряда мертвы. Сначала выполните команду revive.");
    }
    if (m_preparedEnemies.empty())
    {
        throw GameRuleException(
            "Невозможно начать бой: противники не подобраны. Используйте generateEncounter или addEnemy.");
    }

    m_tracker.Clear();
    m_tracker.SetName(encounterName);
    m_pendingRewards.clear();

    for (const auto& hero : m_party.GetMembers())
    {
        if (!hero->IsDefeated())
        {
            m_tracker.Add(hero, hero->RollInitiative());
        }
    }
    for (const auto& enemy : m_preparedEnemies)
    {
        if (!enemy->IsDefeated())
        {
            m_tracker.Add(enemy, enemy->RollInitiative());
        }
    }

    m_tracker.StartCombat();

    std::ostringstream oss;
    oss << m_tracker.FormatQueue();
    auto actor = m_tracker.GetCurrentActor();
    oss << "Текущий ход: " << actor->GetName() << " [Инициатива " << m_tracker.GetCurrentInitiative() << "]";

    return oss.str();
}

std::shared_ptr<BaseCreature> GameSession::FindCombatant(const std::string& name) const
{
    if (auto exact = m_tracker.FindByName(name))
    {
        return exact;
    }

    std::string targetLower = LowerString(name);
    for (const auto& entry : m_tracker.GetEntries())
    {
        if (entry.creature != nullptr && LowerString(entry.creature->GetName()) == targetLower)
        {
            return entry.creature;
        }
    }

    return nullptr;
}

std::string GameSession::EvaluateBattleOutcome()
{
    if (!m_tracker.IsActive())
    {
        return "";
    }

    bool anyEnemyAlive = false;
    for (const auto& entry : m_tracker.GetEntries())
    {
        if (auto* enemy = dynamic_cast<EnemyCreature*>(entry.creature.get()))
        {
            if (!enemy->IsDefeated())
            {
                anyEnemyAlive = true;
                break;
            }
        }
    }

    if (!anyEnemyAlive)
    {
        m_tracker.EndCombat();
        m_preparedEnemies.clear();

        std::ostringstream oss;
        oss << "\n--- ПОБЕДА ОТРЯДА \"" << m_party.GetName() << "\" ---\n";

        Coins totalCoins{};
        int totalXp = 0;
        std::vector<std::pair<std::string, std::string>> items;

        for (const Reward& r : m_pendingRewards)
        {
            totalCoins += r.GetCoins();
            totalXp += r.GetXp();
            if (r.HasItem())
            {
                items.emplace_back(r.GetItemName(), r.GetItemRarity());
            }
        }

        if (totalCoins > Coins{} || totalXp > 0)
        {
            oss << m_party.DistributeReward(Reward{totalCoins, totalXp});
        }
        for (const auto& [itemName, itemRarity] : items)
        {
            oss << m_party.DistributeReward(Reward{itemName, itemRarity});
        }

        m_pendingRewards.clear();
        m_tracker.LogEvent("Победа отряда. Награды распределены.");
        return oss.str();
    }

    if (m_party.IsDefeated())
    {
        m_party.MarkAllDefeated();
        m_tracker.EndCombat();
        m_preparedEnemies.clear();
        m_pendingRewards.clear();
        m_tracker.LogEvent("Поражение отряда. Все персонажи погибли.");

        return "\n=== ПОРАЖЕНИЕ ОТРЯДА \"" + m_party.GetName() +
               "\" ===\nВсе персонажи получили статус \"Мертв\". Для продолжения воскресите героев командой revive.";
    }

    return "";
}

std::string GameSession::GetBattleStatus() const
{
    if (!m_tracker.IsActive())
    {
        return "Активного боя сейчас нет.\n" + m_party.FormatParty() + "\n" + GetPreparedEnemiesSummary();
    }
    return m_tracker.FormatQueue();
}

std::string GameSession::GetCurrentActorAbilities() const
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Бой не активен.");
    }

    auto actor = m_tracker.GetCurrentActor();
    if (actor == nullptr)
    {
        throw GameRuleException("Не удалось определить активного участника.");
    }

    const auto& abilities = actor->GetAbilities();
    std::ostringstream oss;
    oss << "Способности персонажа " << actor->GetName() << ":\n";
    if (abilities.empty())
    {
        oss << "  (нет доступных способностей)\n";
        return oss.str();
    }

    for (std::size_t i = 0; i < abilities.size(); ++i)
    {
        oss << "  " << (i + 1) << ". " << abilities[i]->Describe() << "\n";
    }
    return oss.str();
}

std::string GameSession::UseCurrentActorAbility(std::size_t oneBasedIndex, const std::string& targetName)
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя применить способность: бой не запущен.");
    }
    if (oneBasedIndex == 0)
    {
        throw InvalidStatException("Номер способности должен начинаться с 1.");
    }

    auto actor = m_tracker.GetCurrentActor();
    if (actor == nullptr)
    {
        throw GameRuleException("Нет активного существа.");
    }

    auto target = FindCombatant(targetName);
    if (target == nullptr)
    {
        throw GameRuleException("Цель \"" + targetName + "\" не найдена среди участников боя.");
    }

    ActionResult result = actor->UseAbility(oneBasedIndex - 1, *target);
    m_tracker.LogEvent(result.description);

    std::ostringstream oss;
    oss << result.description;

    if (auto* enemyTarget = dynamic_cast<EnemyCreature*>(target.get()))
    {
        if (enemyTarget->IsDefeated())
        {
            Reward loot = m_lootGenerator.GenerateLoot(*enemyTarget);
            m_pendingRewards.push_back(loot);
            m_tracker.RemoveDefeated();
            oss << "\n" << enemyTarget->GetName() << " повержен и удалён из трекера ходов!\n" << loot.Describe();
        }
    }

    std::string outcome = EvaluateBattleOutcome();
    if (!outcome.empty())
    {
        oss << outcome;
    }

    return oss.str();
}

std::string GameSession::RollCurrentActorDeathSave()
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Бой не активен.");
    }

    auto actor = m_tracker.GetCurrentActor();
    auto* hero = dynamic_cast<PlayerCharacter*>(actor.get());
    if (hero == nullptr)
    {
        throw GameRuleException("Спасброски от смерти совершают только персонажи игроков.");
    }

    std::string msg = hero->RollDeathSavingThrow();
    m_tracker.LogEvent(msg);

    std::string outcome = EvaluateBattleOutcome();
    if (!outcome.empty())
    {
        return msg + outcome;
    }
    return msg;
}

std::string GameSession::ApplyCondition(const std::string& targetName, const std::string& conditionName,
                                        int durationRounds, bool blocksActions)
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Наложение временных состояний доступно во время боя.");
    }

    auto target = FindCombatant(targetName);
    if (target == nullptr)
    {
        throw GameRuleException("Существо \"" + targetName + "\" не найдено в бою.");
    }

    Condition cond{conditionName, durationRounds, blocksActions};
    if (!target->ApplyCondition(cond))
    {
        throw DeadCreatureException(target->GetName());
    }

    std::string msg = "На " + target->GetName() + " наложено состояние: " + cond.Describe();
    m_tracker.LogEvent(msg);
    return msg;
}

std::string GameSession::NextTurn()
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Бой не активен.");
    }

    std::string turnInfo = m_tracker.NextTurn();
    std::string outcome  = EvaluateBattleOutcome();
    if (!outcome.empty())
    {
        return turnInfo + outcome;
    }

    if (auto current = m_tracker.GetCurrentActor())
    {
        if (auto* hero = dynamic_cast<PlayerCharacter*>(current.get()))
        {
            if (hero->IsUnconscious())
            {
                turnInfo += "\nВнимание: " + hero->GetName() + " без сознания (0 HP). Выполните команду deathSave.";
            }
        }
    }

    return turnInfo;
}

std::string GameSession::EndBattle()
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Активного боя нет.");
    }
    m_tracker.EndCombat();
    m_pendingRewards.clear();
    return "Бой завершён вручную ведущим игры.";
}

std::string GameSession::GetCombatLog() const
{
    return m_tracker.FormatCombatLog();
}

std::string GameSession::GetBattleExtremes() const
{
    auto lowest  = m_tracker.FindLowestHP();
    auto highest = m_tracker.FindHighestHP();
    if (lowest == nullptr || highest == nullptr)
    {
        return "В трекере ходов нет участников.";
    }

    std::ostringstream oss;
    oss << "Минимальное здоровье: " << lowest->Describe() << "\n"
        << "Максимальное здоровье: " << highest->Describe();
    return oss.str();
}
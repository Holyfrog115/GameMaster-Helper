#include "app/gamesession.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "model/ability.hpp"
#include "model/condition.hpp"
#include "model/damagetype.hpp"
#include "policy/immunitydp.hpp"
#include "policy/resistancedp.hpp"
#include "policy/vulnerabilitydp.hpp"
#include <algorithm>
#include <cctype>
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
    , m_encounterGenerator{1000}
{
    InitializeDefaultBestiary();
}

void GameSession::InitializeDefaultBestiary()
{
    // 1. Кобольд
    auto kobold = std::make_unique<EnemyCreature>(7, 15, 9, 8, 7, 8, "Кобольд", 5, 0.125, 25, "Гуманоид", 12);
    kobold->AddAbility(std::make_shared<AttackAbility>("Кинжал", "1d4", DamageType::Piercing, "dex", true));
    kobold->AddAbility(std::make_shared<AttackAbility>("Праща", "1d4", DamageType::Bludgeoning, "dex", true));
    m_bestiary.Register("kobold", std::move(kobold));

    // 2. Разбойник
    auto bandit = std::make_unique<EnemyCreature>(11, 12, 12, 10, 10, 10, "Разбойник", 11, 0.125, 25, "Гуманоид", 12);
    bandit->AddAbility(std::make_shared<AttackAbility>("Ятаган", "1d6", DamageType::Slashing, "dex", true));
    bandit->AddAbility(std::make_shared<AttackAbility>("Легкий арбалет", "1d8", DamageType::Piercing, "dex", true));
    m_bestiary.Register("bandit", std::move(bandit));

    // 3. Гоблин
    auto goblin = std::make_unique<EnemyCreature>(8, 14, 10, 10, 8, 8, "Гоблин", 7, 0.25, 50, "Гуманоид", 13);
    goblin->AddAbility(std::make_shared<AttackAbility>("Ятаган", "1d6", DamageType::Slashing, "dex", true));
    goblin->AddAbility(std::make_shared<AttackAbility>("Короткий лук", "1d6", DamageType::Piercing, "dex", true));
    m_bestiary.Register("goblin", std::move(goblin));

    // 4. Скелет
    auto skeleton = std::make_unique<EnemyCreature>(10, 14, 15, 6, 8, 5, "Скелет", 13, 0.25, 50, "Нежить", 13);
    skeleton->SetDamagePolicy(DamageType::Bludgeoning, std::make_shared<VulnerabilityDamagePolicy>());
    skeleton->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    skeleton->AddAbility(std::make_shared<AttackAbility>("Короткий меч", "1d6", DamageType::Piercing, "dex", true));
    skeleton->AddAbility(std::make_shared<AttackAbility>("Короткий лук", "1d6", DamageType::Piercing, "dex", true));
    m_bestiary.Register("skeleton", std::move(skeleton));

    // 5. Зомби
    auto zombie = std::make_unique<EnemyCreature>(13, 6, 16, 3, 6, 5, "Зомби", 22, 0.25, 50, "Нежить", 8);
    zombie->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    zombie->AddAbility(std::make_shared<AttackAbility>("Тяжелый удар", "1d6", DamageType::Bludgeoning, "str", true));
    m_bestiary.Register("zombie", std::move(zombie));

    // 6. Орк
    auto orc = std::make_unique<EnemyCreature>(16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид", 13);
    orc->AddAbility(std::make_shared<AttackAbility>("Секира", "1d12", DamageType::Slashing, "str", true));
    orc->AddAbility(std::make_shared<AttackAbility>("Метательное копье", "1d6", DamageType::Piercing, "str", true));
    m_bestiary.Register("orc", std::move(orc));

    // 7. Упырь
    auto ghoul = std::make_unique<EnemyCreature>(13, 15, 10, 7, 10, 6, "Упырь", 22, 1.0, 200, "Нежить", 12);
    ghoul->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    ghoul->AddAbility(std::make_shared<AttackAbility>("Укус", "2d6", DamageType::Piercing, "str", true));
    ghoul->AddAbility(std::make_shared<AttackAbility>("Когти", "2d4", DamageType::Slashing, "dex", true,
                                                      Condition{"Паралич", 1, true}));
    m_bestiary.Register("ghoul", std::move(ghoul));

    // 8. Гигантский паук
    auto spider = std::make_unique<EnemyCreature>(14, 16, 12, 2, 11, 4, "Гигантский паук", 26, 1.0, 200, "Зверь", 14);
    spider->AddAbility(std::make_shared<AttackAbility>("Ядовитый укус", "1d8", DamageType::Piercing, "dex", true,
                                                       Condition{"Отравлен", 2, false}));
    spider->AddAbility(std::make_shared<AttackAbility>("Кислотная паутина", "1d4", DamageType::Acid, "dex", "dex",
                                                       false, Condition{"Опутан", 1, true}, false));
    m_bestiary.Register("spider", std::move(spider));

    // 9. Лютый волк
    auto wolf = std::make_unique<EnemyCreature>(17, 15, 15, 3, 12, 7, "Лютый волк", 37, 1.0, 200, "Зверь", 14);
    wolf->AddAbility(std::make_shared<AttackAbility>("Укус", "2d6", DamageType::Piercing, "str", true,
                                                     Condition{"Сбит с ног", 1, false}));
    m_bestiary.Register("wolf", std::move(wolf));

    // 10. Фанатик культа
    auto fanatic =
        std::make_unique<EnemyCreature>(11, 14, 12, 10, 13, 14, "Фанатик культа", 33, 2.0, 450, "Гуманоид", 13);
    fanatic->AddAbility(std::make_shared<AttackAbility>("Нечестивый жар", "2d8", DamageType::Necrotic, "wis", "wis",
                                                        true, std::nullopt, true));
    fanatic->AddAbility(std::make_shared<AttackAbility>("Кинжал", "1d4", DamageType::Piercing, "dex", true));
    fanatic->AddAbility(std::make_shared<HealAbility>("Темное исцеление", "1d8", "wis", true));
    m_bestiary.Register("cult_fanatic", std::move(fanatic));

    // 11. Огр
    auto ogre = std::make_unique<EnemyCreature>(19, 8, 16, 5, 7, 7, "Огр", 59, 2.0, 450, "Великан", 11);
    ogre->AddAbility(std::make_shared<AttackAbility>("Палица", "2d8", DamageType::Bludgeoning, "str", true));
    ogre->AddAbility(std::make_shared<AttackAbility>("Метательное копье", "2d6", DamageType::Piercing, "str", true));
    m_bestiary.Register("ogre", std::move(ogre));

    // 12. Зимний волк
    auto winterWolf = std::make_unique<EnemyCreature>(18, 13, 14, 7, 12, 8, "Зимний волк", 75, 3.0, 700, "Монстр", 13);
    winterWolf->SetDamagePolicy(DamageType::Cold, std::make_shared<ImmunityDamagePolicy>());
    winterWolf->AddAbility(std::make_shared<AttackAbility>("Ледяной укус", "2d6", DamageType::Piercing, "str", true,
                                                           Condition{"Сбит с ног", 1, false}));
    winterWolf->AddAbility(std::make_shared<AttackAbility>("Морозное дыхание", "4d8", DamageType::Cold, "con", "dex",
                                                           true, std::nullopt, true));
    m_bestiary.Register("winter_wolf", std::move(winterWolf));

    // 13. Совомед
    auto owlbear = std::make_unique<EnemyCreature>(20, 12, 17, 3, 12, 7, "Совомед", 59, 3.0, 700, "Монстр", 13);
    owlbear->AddAbility(std::make_shared<AttackAbility>("Когти", "2d8", DamageType::Slashing, "str", true));
    owlbear->AddAbility(std::make_shared<AttackAbility>("Клюв", "1d10", DamageType::Piercing, "str", true));
    m_bestiary.Register("owlbear", std::move(owlbear));

    // 14. Призрак
    auto ghost = std::make_unique<EnemyCreature>(7, 13, 10, 10, 12, 17, "Призрак", 45, 4.0, 1100, "Нежить", 11);
    ghost->SetDamagePolicy(DamageType::Cold, std::make_shared<ImmunityDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Necrotic, std::make_shared<ImmunityDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Slashing, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Piercing, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Bludgeoning, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Fire, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Acid, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Lightning, std::make_shared<ResistanceDamagePolicy>());
    ghost->SetDamagePolicy(DamageType::Thunder, std::make_shared<ResistanceDamagePolicy>());
    ghost->AddAbility(std::make_shared<AttackAbility>("Увядающее касание", "4d6", DamageType::Necrotic, "cha", false,
                                                      std::nullopt, false));
    ghost->AddAbility(std::make_shared<AttackAbility>("Пугающий вопль", "2d6", DamageType::Psychic, "cha", "wis", false,
                                                      Condition{"Испуган", 2, false}, true));
    m_bestiary.Register("ghost", std::move(ghost));

    // 15. Тролль
    auto troll = std::make_unique<EnemyCreature>(18, 13, 20, 7, 9, 7, "Тролль", 84, 5.0, 1800, "Великан", 15);
    troll->SetDamagePolicy(DamageType::Fire, std::make_shared<VulnerabilityDamagePolicy>());
    troll->SetDamagePolicy(DamageType::Acid, std::make_shared<VulnerabilityDamagePolicy>());
    troll->AddAbility(std::make_shared<AttackAbility>("Когти", "2d6", DamageType::Slashing, "str", true));
    troll->AddAbility(std::make_shared<AttackAbility>("Укус", "1d6", DamageType::Piercing, "str", true));
    m_bestiary.Register("troll", std::move(troll));

    // 16. Огненный элементаль
    auto elemental =
        std::make_unique<EnemyCreature>(10, 17, 16, 6, 10, 7, "Огненный элементаль", 102, 5.0, 1800, "Элементаль", 13);
    elemental->SetDamagePolicy(DamageType::Fire, std::make_shared<ImmunityDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Poison, std::make_shared<ImmunityDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Slashing, std::make_shared<ResistanceDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Piercing, std::make_shared<ResistanceDamagePolicy>());
    elemental->SetDamagePolicy(DamageType::Bludgeoning, std::make_shared<ResistanceDamagePolicy>());
    elemental->AddAbility(std::make_shared<AttackAbility>("Касание пламени", "2d6", DamageType::Fire, "dex", true));
    m_bestiary.Register("elemental", std::move(elemental));

    // 17. Молодой красный дракон
    auto dragon = std::make_unique<EnemyCreature>(20, 10, 20, 14, 11, 19, "Молодой красный дракон", 178, 10.0, 5900,
                                                  "Дракон", 18);
    dragon->SetDamagePolicy(DamageType::Fire, std::make_shared<ImmunityDamagePolicy>());
    dragon->AddAbility(std::make_shared<AttackAbility>("Укус", "2d10", DamageType::Piercing, "str", true));
    dragon->AddAbility(std::make_shared<AttackAbility>("Когти", "2d6", DamageType::Slashing, "str", true));
    dragon->AddAbility(std::make_shared<AttackAbility>("Огненное дыхание", "8d6", DamageType::Fire, "con", "dex", true,
                                                       std::nullopt, true));
    m_bestiary.Register("young_red_dragon", std::move(dragon));
}

void GameSession::AssignDefaultHeroAbilities(PlayerCharacter& hero)
{
    std::string cls = LowerString(hero.GetClass());
    if (cls == "воин" || cls == "fighter")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Длинный меч", "1d8", DamageType::Slashing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Тяжелый арбалет", "1d10", DamageType::Piercing, "dex", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Удар щитом", "1d6", DamageType::Bludgeoning, "str", true,
                                                        Condition{"Оглушен", 1, true}));
        hero.AddAbility(std::make_shared<AttackAbility>("Рассекающий выпад", "1d8", DamageType::Slashing, "str", "dex",
                                                        false, std::nullopt, false));
        hero.AddAbility(std::make_shared<HealAbility>("Второе дыхание", "1d10+3", "", false));
    }
    else if (cls == "варвар" || cls == "barbarian")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Двуручный топор", "1d12", DamageType::Slashing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Метательное копье", "1d6", DamageType::Piercing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Оглушающий удар", "1d6", DamageType::Bludgeoning, "str", true,
                                                        Condition{"Оглушен", 1, true}));
        hero.AddAbility(std::make_shared<AttackAbility>("Сокрушительный натиск", "2d6", DamageType::Bludgeoning, "str",
                                                        "con", true, Condition{"Сбит с ног", 1, true}, false));
        hero.AddAbility(std::make_shared<AttackAbility>("Яростный рев", "1d4", DamageType::Thunder, "str", "wis", false,
                                                        Condition{"Испуган", 2, false}, false));
    }
    else if (cls == "жрец" || cls == "cleric")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Священное пламя", "1d8", DamageType::Radiant, "wis", "dex",
                                                        false, std::nullopt, false));
        hero.AddAbility(std::make_shared<AttackAbility>("Булава", "1d6", DamageType::Bludgeoning, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Направляющий снаряд", "4d6", DamageType::Radiant, "wis", false,
                                                        Condition{"Помечен светом", 1, false}, true));
        hero.AddAbility(std::make_shared<AttackAbility>("Колокол мертвых", "1d12", DamageType::Necrotic, "wis", "wis",
                                                        false, std::nullopt, false));
        hero.AddAbility(std::make_shared<HealAbility>("Лечащее слово", "1d8", "wis", true));
        hero.AddAbility(std::make_shared<HealAbility>("Молитва исцеления", "2d8", "wis", true));
    }
    else if (cls == "маг" || cls == "волшебник" || cls == "wizard")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Огненный снаряд", "1d10", DamageType::Fire, "int", false,
                                                        std::nullopt, false));
        hero.AddAbility(std::make_shared<AttackAbility>("Луч холода", "1d8", DamageType::Cold, "int", false,
                                                        Condition{"Замедлен", 1, false}, false));
        hero.AddAbility(std::make_shared<AttackAbility>("Волна грома", "2d8", DamageType::Thunder, "int", "con", true,
                                                        Condition{"Отброшен", 1, false}, true));
        hero.AddAbility(std::make_shared<AttackAbility>("Огненный шар", "4d6", DamageType::Fire, "int", "dex", true,
                                                        std::nullopt, true));
    }
    else if (cls == "плут" || cls == "rogue")
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Рапира", "1d8", DamageType::Piercing, "dex", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Короткий лук", "1d6", DamageType::Piercing, "dex", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Скрытая атака", "3d6", DamageType::Piercing, "dex", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Отравленный кинжал", "1d4", DamageType::Poison, "dex", true,
                                                        Condition{"Отравлен", 2, false}, false));
    }
    else
    {
        hero.AddAbility(std::make_shared<AttackAbility>("Атака оружием", "1d8", DamageType::Slashing, "str", true));
        hero.AddAbility(std::make_shared<AttackAbility>("Бросок кинжала", "1d4", DamageType::Piercing, "dex", true));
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
    return "Персонаж \"" + name + "\" удален из отряда.";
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
    return "Персонаж \"" + name + "\" воскрешен (" + std::to_string(hp) + " HP).";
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
    oss << "Расчетный шанс победы отряда: " << std::fixed << std::setprecision(1) << winChance << "%";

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
        throw GameRuleException("Группа противников еще не подобрана.");
    }

    double winChance = m_encounterGenerator.SimulateCombat(m_party, m_preparedEnemies);
    std::ostringstream oss;
    oss << "Результат симуляции (" << m_encounterGenerator.GetSimulations() << " боев): шанс победы отряда \""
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

    if (customName.empty())
    {
        enemyPtr->SetName(MakeUniqueEnemyName(enemyPtr->GetName()));
    }
    else if (IsEnemyNameTaken(customName))
    {
        throw GameRuleException("Участник с именем \"" + customName + "\" уже присутствует в текущем столкновении.");
    }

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
    oss << ui::ClearScreen << m_tracker.FormatQueue();
    if (auto actor = m_tracker.GetCurrentActor())
    {
        oss << "\n"
            << ui::Yellow << "Текущий ход: " << actor->GetName() << " [Инициатива " << m_tracker.GetCurrentInitiative()
            << "]" << ui::Reset << "\n";
        if (actor->CanAct())
        {
            oss << GetCurrentActorAbilities();
        }
    }
    return oss.str();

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

std::shared_ptr<BaseCreature> GameSession::ResolveTarget(const std::string& target) const
{
    bool isNumber =
        !target.empty() && std::ranges::all_of(target, [](unsigned char ch) { return std::isdigit(ch) != 0; });

    if (isNumber)
    {
        const auto& entries = m_tracker.GetEntries();
        if (entries.empty())
        {
            throw GameRuleException("В трекере ходов нет участников.");
        }

        std::size_t idx = std::stoul(target);
        if (idx == 0 || idx > entries.size())
        {
            throw InvalidStatException("Некорректный номер цели (доступно от 1 до " + std::to_string(entries.size()) +
                                       ").");
        }
        return entries[idx - 1].creature;
    }

    auto found = FindCombatant(target);
    if (found == nullptr)
    {
        throw GameRuleException("Цель \"" + target + "\" не найдена среди участников боя.");
    }
    return found;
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
        oss << ui::ClearScreen << ui::Bold << ui::Green << "=== ПОБЕДА ОТРЯДА \"" << m_party.GetName()
            << "\" ===" << ui::Reset << "\n\n";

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

        std::ostringstream oss;
        oss << ui::ClearScreen << ui::Bold << ui::Red << "=== ПОРАЖЕНИЕ ОТРЯДА \"" << m_party.GetName()
            << "\" ===" << ui::Reset << "\n\n"
            << ui::Yellow << "Все персонажи получили статус \"Мертв\"." << ui::Reset
            << " Для продолжения воскресите героев командой " << ui::Cyan << "revive" << ui::Reset << ".";
        return oss.str();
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

    auto target = ResolveTarget(targetName);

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
            oss << "\n" << enemyTarget->GetName() << " повержен и удален из трекера ходов!\n" << loot.Describe();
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

    auto target = ResolveTarget(targetName);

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
    if (!m_tracker.IsActive())
    {
        return turnInfo;
    }

    std::ostringstream oss;
    oss << ui::ClearScreen << m_tracker.FormatQueue() << "\n" << ui::Yellow << turnInfo << ui::Reset;

    if (auto current = m_tracker.GetCurrentActor())
    {
        if (auto* hero = dynamic_cast<PlayerCharacter*>(current.get()); hero != nullptr && hero->IsUnconscious())
        {
            oss << "\n"
                << ui::Yellow << "Внимание: " << hero->GetName() << " без сознания (0 HP). Выполните команду deathSave."
                << ui::Reset;
        }
        else if (current->CanAct())
        {
            oss << "\n" << GetCurrentActorAbilities();
        }
    }

    return oss.str();
}

std::string GameSession::EndBattle()
{
    if (!m_tracker.IsActive())
    {
        throw GameRuleException("Активного боя нет.");
    }
    m_tracker.EndCombat();
    m_pendingRewards.clear();
    return "Бой завершен вручную ведущим игры.";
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

bool GameSession::IsEnemyNameTaken(const std::string& name) const
{
    std::string targetLower = LowerString(name);
    if (m_tracker.IsActive())
    {
        return FindCombatant(name) != nullptr;
    }

    return std::ranges::any_of(m_preparedEnemies, [&targetLower](const std::shared_ptr<EnemyCreature>& enemy)
                               { return enemy != nullptr && LowerString(enemy->GetName()) == targetLower; });
}

std::string GameSession::MakeUniqueEnemyName(const std::string& baseName) const
{
    if (!IsEnemyNameTaken(baseName))
    {
        return baseName;
    }

    int counter = 2;
    while (true)
    {
        std::string candidate = baseName + " #" + std::to_string(counter);
        if (!IsEnemyNameTaken(candidate))
        {
            return candidate;
        }
        ++counter;
    }
}

std::string GameSession::AddCustomEnemy(const std::string& name, int maxHp, int armorClass, double cr, int xpReward,
                                        const std::string& type, const std::string& attackDice, DamageType damageType,
                                        int customInitiative)
{
    if (name.empty())
    {
        throw InvalidStatException("Имя противника не может быть пустым.");
    }

    std::string finalName = MakeUniqueEnemyName(name);
    auto enemyPtr =
        std::make_shared<EnemyCreature>(12, 12, 12, 10, 10, 10, finalName, maxHp, cr, xpReward, type, armorClass);
    enemyPtr->AddAbility(std::make_shared<AttackAbility>("Атака", attackDice, damageType, "str", true));

    if (m_tracker.IsActive())
    {
        int init = (customInitiative >= 0) ? customInitiative : enemyPtr->RollInitiative();
        m_tracker.Add(enemyPtr, init);
        return "Пользовательское подкрепление вступило в бой: " + enemyPtr->Describe() + " [Инициатива " +
               std::to_string(init) + "]";
    }

    m_preparedEnemies.push_back(enemyPtr);
    return "В список противников добавлен пользовательский враг: " + enemyPtr->Describe();
}

std::string GameSession::RemovePreparedEnemy(const std::string& name)
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя удалять врагов из списка подготовки во время активного боя.");
    }

    std::string targetLower = LowerString(name);
    auto it = std::ranges::find_if(m_preparedEnemies, [&targetLower](const std::shared_ptr<EnemyCreature>& enemy)
                                   { return enemy != nullptr && LowerString(enemy->GetName()) == targetLower; });
    if (it == m_preparedEnemies.end())
    {
        throw GameRuleException("Противник \"" + name + "\" не найден в списке подготовки.");
    }

    std::string removedName = (*it)->GetName();
    m_preparedEnemies.erase(it);
    return "Противник \"" + removedName + "\" удалён из списка подготовки.";
}

std::string GameSession::ClearPreparedEnemies()
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя очищать список подготовки во время активного боя.");
    }
    if (m_preparedEnemies.empty())
    {
        return "Список подготовленных противников и так пуст.";
    }

    std::size_t count = m_preparedEnemies.size();
    m_preparedEnemies.clear();
    return "Список подготовленных противников очищен (удалено: " + std::to_string(count) + ").";
}

std::shared_ptr<BaseCreature> GameSession::ResolveAnyTarget(const std::string& target) const
{
    if (m_tracker.IsActive())
    {
        return ResolveTarget(target);
    }

    bool isNumber =
        !target.empty() && std::ranges::all_of(target, [](unsigned char ch) { return std::isdigit(ch) != 0; });
    if (isNumber)
    {
        throw GameRuleException(
            "Вне боя указывайте имя цели (номера участников доступны во время боя из команды status).");
    }

    std::string targetLower = LowerString(target);
    for (const auto& hero : m_party.GetMembers())
    {
        if (hero != nullptr && LowerString(hero->GetName()) == targetLower)
        {
            return hero;
        }
    }
    for (const auto& enemy : m_preparedEnemies)
    {
        if (enemy != nullptr && LowerString(enemy->GetName()) == targetLower)
        {
            return enemy;
        }
    }

    throw GameRuleException("Цель \"" + target + "\" не найдена в отряде или среди подготовленных противников.");
}

std::string GameSession::ApplyDirectDamage(const std::string& targetName, int amount, DamageType damageType)
{
    auto target      = ResolveAnyTarget(targetName);
    auto* heroTarget = dynamic_cast<PlayerCharacter*>(target.get());
    bool wasAtZero   = (amount > 0 && heroTarget != nullptr && heroTarget->GetCurrentHp() == 0);
    int actualDamage = target->TakeDamage(amount, damageType);

    std::ostringstream oss;
    if (wasAtZero && heroTarget != nullptr)
    {
        oss << "Ведущий наносит урон по персонажу без сознания " << heroTarget->GetName()
            << " (провалов спасбросков от смерти: " << heroTarget->GetFailedSavingThrows() << "/3"
            << (heroTarget->IsDefeated() ? ", персонаж погиб" : "") << ").";
    }
    else
    {
        oss << "Ведущий наносит " << actualDamage << " ед. урона (" << DamageTypeToString(damageType)
            << ", базовый: " << amount << ") цели " << target->GetName() << " (HP: " << target->GetCurrentHp() << "/"
            << target->GetMaxHp() << ").";
    }

    if (m_tracker.IsActive())
    {
        m_tracker.LogEvent(oss.str());

        if (auto* enemyTarget = dynamic_cast<EnemyCreature*>(target.get()))
        {
            if (enemyTarget->IsDefeated())
            {
                Reward loot = m_lootGenerator.GenerateLoot(*enemyTarget);
                m_pendingRewards.push_back(loot);
                m_tracker.RemoveDefeated();
                oss << "\n" << enemyTarget->GetName() << " повержен и удален из трекера ходов!\n" << loot.Describe();
            }
        }

        std::string outcome = EvaluateBattleOutcome();
        if (!outcome.empty())
        {
            oss << outcome;
        }
    }
    else if (auto* enemyTarget = dynamic_cast<EnemyCreature*>(target.get()))
    {
        if (enemyTarget->IsDefeated())
        {
            std::erase_if(m_preparedEnemies,
                          [enemyTarget](const std::shared_ptr<EnemyCreature>& e) { return e.get() == enemyTarget; });
            oss << "\n" << enemyTarget->GetName() << " погиб и удален из списка подготовки.";
        }
    }

    return oss.str();
}

std::string GameSession::ApplyDirectHeal(const std::string& targetName, int amount)
{
    auto target  = ResolveAnyTarget(targetName);
    int restored = target->Heal(amount);

    std::string msg = "Ведущий исцеляет " + target->GetName() + " на " + std::to_string(restored) +
                      " HP (текущее здоровье: " + std::to_string(target->GetCurrentHp()) + "/" +
                      std::to_string(target->GetMaxHp()) + ").";
    if (m_tracker.IsActive())
    {
        m_tracker.LogEvent(msg);
    }
    return msg;
}

std::string GameSession::GetPrompt() const
{
    if (!m_tracker.IsActive())
    {
        return std::string{ui::Dim} + "[Подготовка] " + ui::Reset + "> ";
    }
    auto actor       = m_tracker.GetCurrentActor();
    std::string name = actor ? actor->GetName() : "?";
    return std::string{ui::Cyan} + "[Р" + std::to_string(m_tracker.GetRound()) + " | " + name + "] " + ui::Reset + "> ";
}

bool GameSession::IsBattleActive() const
{
    return m_tracker.IsActive();
}

bool GameSession::HasBestiaryKey(const std::string& key) const
{
    return m_bestiary.Contains(LowerString(key));
}

std::string GameSession::RegisterBestiaryEnemy(const std::string& key, const std::string& name, const std::string& type,
                                               int maxHp, int armorClass, double cr, int xpReward,
                                               const std::string& attackName, const std::string& attackDice,
                                               DamageType damageType, const std::string& attackStat, int str, int dex,
                                               int con, int intel, int wis, int cha)
{
    std::string normalizedKey = LowerString(key);
    if (normalizedKey.empty())
    {
        throw InvalidStatException("Ключ шаблона не может быть пустым.");
    }
    if (m_bestiary.Contains(normalizedKey))
    {
        throw GameRuleException("Шаблон с ключом \"" + normalizedKey + "\" уже есть в бестиарии.");
    }
    if (name.empty())
    {
        throw InvalidStatException("Имя существа не может быть пустым.");
    }

    // Проверка корректности формулы костей до сохранения
    RollDiceFormula(attackDice);

    auto enemy =
        std::make_unique<EnemyCreature>(str, dex, con, intel, wis, cha, name, maxHp, cr, xpReward, type, armorClass);
    enemy->AddAbility(std::make_shared<AttackAbility>(attackName, attackDice, damageType, attackStat, true));

    std::string desc = enemy->Describe();
    m_bestiary.Register(normalizedKey, std::move(enemy));

    return "В бестиарий добавлен новый шаблон [" + normalizedKey + "]: " + desc;
}

std::string GameSession::ClearParty()
{
    if (m_tracker.IsActive())
    {
        throw GameRuleException("Нельзя очищать отряд во время активного боя.");
    }
    if (m_party.IsEmpty())
    {
        return "Отряд \"" + m_party.GetName() + "\" и так пуст.";
    }

    std::size_t count = m_party.Size();
    m_party.Clear();
    return "Отряд \"" + m_party.GetName() + "\" очищен (удалено персонажей: " + std::to_string(count) + ").";
}
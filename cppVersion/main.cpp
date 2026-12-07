#include "attributes.hpp"
#include "bestiary.hpp"
#include "coins.hpp"
#include "enemycreature.hpp"
#include "exceptions.hpp"
#include "idamagepolicy.hpp"
#include "ilootable.hpp"
#include "lootreward.hpp"
#include "party.hpp"
#include "playercharacter.hpp"
#include "resistancedp.hpp"
#include "treasurechest.hpp"
#include "turntracker.hpp"
#include "utility.hpp"
#include "vulnerabilitydp.hpp"
#include <iomanip>
#include <iostream>
#include <memory>
#if defined(_WIN32) || defined(_WIN64)
#include <Windows.h>
#endif

int main()
{
#if defined(_WIN32) || defined(_WIN64)
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    std::shared_ptr<PlayerCharacter> character1 =
        std::make_shared<PlayerCharacter>(10, 10, 10, 14, 12, 15, "Робослав II", 5, 65, "Воин");
    std::shared_ptr<PlayerCharacter> character2 =
        std::make_shared<PlayerCharacter>(16, 10, 14, 8, 8, 10, "Иван-Джон-Пьер", 6, 105, "Варвар");
    std::shared_ptr<PlayerCharacter> character3 =
        std::make_shared<PlayerCharacter>(8, 8, 8, 15, 15, 12, "Нилбог", 4, 32, "Жрец");
    std::shared_ptr<EnemyCreature> goblin =
        std::make_shared<EnemyCreature>(12, 14, 10, 8, 8, 6, "Гоблин", 7, 0.25, 50, "Гуманоид");
    std::shared_ptr<EnemyCreature> orc =
        std::make_shared<EnemyCreature>(16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид");

    std::cout << "\n--- ДЕМОНСТРАЦИОННАЯ ПРОГРАММА ДЛЯ ЛР7 ---\n";

    // 1

    std::cout << "1. Контейнеры\n";
    // std::map (бестиарий)
    Bestiary bestiary;
    bestiary.Register("Гоблин",
                      std::make_unique<EnemyCreature>(12, 14, 10, 8, 8, 6, "Гоблин", 7, 0.25, 50, "Гуманоид"));
    bestiary.Register("Орк", std::make_unique<EnemyCreature>(16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид"));
    bestiary.Register("Наемник", std::make_unique<PlayerCharacter>(14, 12, 14, 10, 10, 10, "Наемник", 3, 30, "Воин"));
    bestiary.PrintCatalog();

    // std::vector (BaseCreature) + std::array (Attributes)
    std::vector<std::unique_ptr<BaseCreature>> encounter;
    encounter.push_back(bestiary.Spawn("Наемник", "Стражник Борис"));
    encounter.push_back(bestiary.Spawn("Гоблин", "Гоблин-разведчик"));
    encounter.push_back(bestiary.Spawn("Гоблин", "Гоблин-лучник"));
    encounter.push_back(bestiary.Spawn("Орк", "Орк-воин"));

    // std::list (журнал боя)
    TurnTracker<PlayerCharacter> heroesTurn{"Фаза героев"};
    heroesTurn.Add(character1, 16);
    heroesTurn.Add(character2, 12);
    heroesTurn.Add(character3, 19);

    TurnTracker<EnemyCreature> enemiesTurn{"Фаза врагов"};
    enemiesTurn.Add(goblin, 18);
    enemiesTurn.Add(orc, 10);

    TurnTracker<BaseCreature> combat{"Засада в лесу", 5};
    combat.MergeFrom(heroesTurn);
    combat.MergeFrom(enemiesTurn);
    combat.RunRound();
    combat.PrintCombatLog();

    // 2 + 4

    std::cout << "\n2+4. Алгоритмы и лямбда-функции в алгоритмах\n";
    // Подготовка состояний
    goblin->TakeDamage(7);
    orc->TakeDamage(5);
    character3->TakeDamage(20);

    // min_element + max_element
    std::cout << "min_element + max_element:\n";
    combat.FindLowestHP();
    combat.FindHighestHP();

    // copy_if
    std::cout << "copy_if:\n";
    Party party{std::vector<std::shared_ptr<PlayerCharacter>>{character1, character2, character3}};
    while (!character1->IsDefeated())
    {
        character1->TakeDamage(300);
    }
    Party partyAlive = party.GetAliveMembers();
    std::cout << "Party:\n";
    party.PrintParty();
    std::cout << "PartyAlive:\n";
    partyAlive.PrintParty();

    // filter + transform
    std::cout << "filter + transform:\n";
    combat.PrintAliveSummaries();

    // 3

    std::cout << "\n3. std::variant\n";

    std::vector<LootReward> chestLoot{CoinsReward{Coins{4, 2, 5}}, XpReward{450},
                                      ItemReward{"Кольчуга стража", "Редкий"},
                                      ItemReward{"Каменная статуя дракона", "Уникальный"}, XpReward{1200}};

    std::cout << "Применение наград к " << character1->GetName() << ":\n";
    for (const LootReward& reward : chestLoot)
    {
        ApplyLoot(*character1, reward);
    }

    // 5

    std::cout << "\n5. Захват переменных\n";
    // захват по значению и по ссылке
    int auraBonus = 2;

    auto permanentDamage = [auraBonus](int baseDamage) { return baseDamage + auraBonus; };
    auto dynamicDamage   = [&auraBonus](int baseDamage) { return baseDamage + auraBonus; };

    int baseHit = 10;
    std::cout << "До изменения переменной (auraBonus = " << auraBonus << "):\n";
    std::cout << "  [по значению] итоговый урон: " << permanentDamage(baseHit) << '\n';
    std::cout << "  [по ссылке] итоговый урон: " << dynamicDamage(baseHit) << '\n';

    // изменение переменной
    auraBonus = 6;

    std::cout << "После изменения переменной (auraBonus = " << auraBonus << "):\n";
    std::cout << "  [по значению] итоговый урон: " << permanentDamage(baseHit) << " (осталась копия 2)\n";
    std::cout << "  [по ссылке] итоговый урон: " << dynamicDamage(baseHit) << " (актуальное значение 6)\n";

    std::cout << "\n6. std::function в поле:\n";
    // обычный урон (x1)
    std::cout << "[По умолчанию] Удар на 20:\n  ";
    character2->TakeDamage(20);

    // сопротивление (аналог ResistanceDamagePolicy)
    character2->SetDamagePolicy([](int damage) { return damage / 2; });
    std::cout << "[Сопротивление x0.5] Удар на 20:\n  ";
    character2->TakeDamage(20);

    // уязвимость (аналог VulnerabilityDamagePolicy)
    character2->SetDamagePolicy([](int damage) { return damage * 2; });
    std::cout << "[Уязвимость x2] Удар на 20:\n  ";
    character2->TakeDamage(20);

    std::cout << "\n7. Обобщенная лямбда\n";
    auto printAll = [](const auto& container)
    {
        for (const auto& element : container)
        {
            std::cout << element << "; ";
        }
        std::cout << "\n";
    };

    std::array<int, 6> standardStats{15, 14, 13, 12, 10, 8};
    std::vector<Coins> treasury{Coins{5, 0, 0}, Coins{1, 4, 2}, Coins{0, 8, 9}};
    std::cout << "Вывод std::array<int, 6>:\n";
    printAll(standardStats);
    std::cout << "Вывод std::vector<Coins>:\n";
    printAll(treasury);

    std::cout << "\n";

    return 0;
}
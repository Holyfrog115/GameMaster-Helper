#include "attributes.hpp"
#include "coins.hpp"
#include "enemycreature.hpp"
#include "exceptions.hpp"
#include "idamagepolicy.hpp"
#include "ilootable.hpp"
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

    std::cout << "\n--- ДЕМОНСТРАЦИОННАЯ ПРОГРАММА ДЛЯ ЛР6 ---\n";
    std::cout << "1. ПЕРЕГРУЗКА МЕТОДОВ\n";
    Party party;
    // Перегрузка 1: добавление одного персонажа
    party.AddCharacter(character1);
    // Перегрузка 2: добавление списка персонажей
    party.AddCharacter(std::vector<std::shared_ptr<PlayerCharacter>>{character2, character3});
    party.PrintParty();

    // Перегрузка 1: удаление по номеру в группе
    party.RemoveCharacter(2);
    // Перегрузка 2: удаление по указателю
    party.RemoveCharacter(character1.get());
    party.PrintParty();

    std::cout << "\n2. ПЕРЕГРУЗКА ОПЕРАТОРОВ\n";
    Coins reward{1, 5, 8};
    Coins bonus{0, 7, 5};

    Coins total        = reward + bonus;
    Coins diff         = reward - bonus;
    Coins tripledLeft  = 3 * bonus;
    Coins tripledRight = bonus * 3;
    Coins split        = total / 2;

    std::cout << "reward: " << reward << '\n';
    std::cout << "bonus: " << bonus << '\n';
    std::cout << "reward+bonus: " << total << '\n';
    std::cout << "reward-bonus: " << diff << '\n';
    std::cout << "3 * bonus: " << tripledLeft << '\n';
    std::cout << "bonus * 3: " << tripledRight << '\n';
    std::cout << "total / 2: " << split << '\n';

    Coins wallet{2, 0, 0};
    wallet += reward;
    std::cout << "wallet += reward: " << wallet << '\n';
    wallet -= bonus;
    std::cout << "wallet -= bonus: " << wallet << '\n';

    std::cout << std::boolalpha;
    std::cout << "reward != bonus: " << (reward != bonus) << '\n';
    std::cout << "total >= reward: " << (total >= reward) << "\n";

    std::cout << "\n3. ДРУЖЕСТВЕННАЯ ФУНКЦИИ\n";
    // friend operator<< для Coins
    std::cout << "Кошелёк: " << wallet << " | Награда: " << reward << '\n';
    // Полиморфный вывод через ссылку на базовый класс BaseCreature (без friend)
    std::vector<std::shared_ptr<BaseCreature>> creatures{character1, character2, goblin, orc};
    for (const auto& creature : creatures)
    {
        std::cout << *creature << '\n';
    }

    std::cout << "\n4. ШАБЛОННАЯ ФУНКЦИЯ\n";
    character1->TakeDamage(15);
    std::cout << std::fixed << std::setprecision(1);
    // Вызов с int (процент оставшегося HP)
    double hpPercent = CalculatePercent(character1->GetCurrentHp(), character1->GetMaxHp());
    std::cout << "HP " << character1->GetName() << ": " << hpPercent << "%\n";

    // Вызов с double (доля CR врага от суммарного CR столкновения)
    double totalCr = goblin->GetChallengeRating() + orc->GetChallengeRating();
    double crShare = CalculatePercent(orc->GetChallengeRating(), totalCr);
    std::cout << "Доля CR " << orc->GetName() << ": " << crShare << "%\n";

    // CalculatePercent("10", 20"); // - ошибка

    std::cout << "\n5. ШАБЛОННЫЙ КЛАСС\n";

    TurnTracker<PlayerCharacter> heroesTurn{"Фаза героев"};
    heroesTurn.Add(character1, 16);
    heroesTurn.Add(character2, 12);

    // Точный тип PlayerCharacter& - доступен GetLevel() без dynamic_cast
    std::cout << heroesTurn.GetName() << " (" << heroesTurn.Size() << " уч.) - первый: " << heroesTurn[0].GetName()
              << ", ур. " << heroesTurn[0].GetLevel() << '\n';

    TurnTracker<EnemyCreature> enemiesTurn{"Фаза врагов"};
    enemiesTurn.Add(goblin, 18);
    enemiesTurn.Add(orc, 10);

    // Точный тип EnemyCreature& - доступен GetChallengeRating() без dynamic_cast
    std::cout << enemiesTurn.GetName() << " (" << enemiesTurn.Size() << " уч.) - первый: " << enemiesTurn[0].GetName()
              << ", CR " << enemiesTurn[0].GetChallengeRating() << '\n';

    // Шаблонный метод MergeFrom
    TurnTracker<BaseCreature> combat{"Засада в лесу"};
    combat.MergeFrom(heroesTurn);
    combat.MergeFrom(enemiesTurn);

    std::cout << "Всего в общем трекере \"" << combat.GetName() << "\": " << combat.GetEntries().size() << " уч.\n";

    combat.RunRound();
    goblin->TakeDamage(100);
    combat.RemoveDefeated();
    std::cout << "После раунда " << combat.GetRound()
              << " и удаления поверженных осталось участников: " << combat.Size() << '\n';
    combat.RunRound();

    std::cout << "\n";

    return 0;
}
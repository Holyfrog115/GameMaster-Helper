#include "engine/lootgenerator.hpp"
#include "common/coins.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include <algorithm>
#include <utility>

LootGenerator::LootGenerator()
{
    m_treasureTable = {TreasureTier{0.0,
                                    0.5,
                                    "1d4",
                                    "2d6",
                                    "3d6",
                                    25,
                                    {{"Ржавый кинжал", "Обычный"},
                                     {"Мешочек с целебными травами", "Обычный"},
                                     {"Медный амулет удачи", "Необычный"}}},
                       TreasureTier{0.51,
                                    4.0,
                                    "3d6",
                                    "4d6",
                                    "2d10",
                                    45,
                                    {{"Зелье лечения", "Обычный"},
                                     {"Серебряное кольцо с гранатом", "Необычный"},
                                     {"Закалённый длинный меч +1", "Необычный"},
                                     {"Свиток огненного шара", "Редкий"}}},
                       TreasureTier{4.01,
                                    10.0,
                                    "6d10",
                                    "5d10",
                                    "4d10",
                                    65,
                                    {{"Кольчуга стража", "Редкий"},
                                     {"Плащ защиты", "Редкий"},
                                     {"Большое зелье лечения", "Необычный"},
                                     {"Рунный боевой молот", "Редкий"}}},
                       TreasureTier{10.01,
                                    30.0,
                                    "12d10",
                                    "10d10",
                                    "6d10",
                                    85,
                                    {{"Клинок драконоборца", "Очень редкий"},
                                     {"Доспех неуязвимости", "Легендарный"},
                                     {"Корона архимага", "Очень редкий"}}}};
}

void LootGenerator::AddTreasureTier(TreasureTier tier)
{
    if (tier.minCr < 0.0 || tier.maxCr < tier.minCr)
    {
        throw InvalidStatException("Некорректный диапазон рейтинга опасности в таблице сокровищ.");
    }
    m_treasureTable.push_back(std::move(tier));
}

Reward LootGenerator::GenerateLoot(const EnemyCreature& enemy) const
{
    double cr = enemy.GetChallengeRating();
    int xp    = enemy.GetXpReward();

    const TreasureTier* matchedTier = nullptr;
    for (const auto& tier : m_treasureTable)
    {
        if (cr >= tier.minCr && cr <= tier.maxCr)
        {
            matchedTier = &tier;
            break;
        }
    }

    if (matchedTier == nullptr && !m_treasureTable.empty())
    {
        matchedTier = &m_treasureTable.back();
    }

    if (matchedTier == nullptr)
    {
        return Reward{Coins{}, xp};
    }

    long long gold   = std::max(0, RollDiceFormula(matchedTier->goldDice));
    long long silver = std::max(0, RollDiceFormula(matchedTier->silverDice));
    long long copper = std::max(0, RollDiceFormula(matchedTier->copperDice));
    Coins coins{gold, silver, copper};

    std::string itemName;
    std::string itemRarity;
    if (!matchedTier->itemTable.empty() && RollDice(1, 100) <= matchedTier->itemDropChancePercent)
    {
        int idx    = RollDice(1, static_cast<int>(matchedTier->itemTable.size())) - 1;
        itemName   = matchedTier->itemTable[static_cast<std::size_t>(idx)].first;
        itemRarity = matchedTier->itemTable[static_cast<std::size_t>(idx)].second;
    }

    return Reward{coins, xp, std::move(itemName), std::move(itemRarity)};
}
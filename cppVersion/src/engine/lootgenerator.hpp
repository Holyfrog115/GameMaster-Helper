#pragma once
#include "model/enemycreature.hpp"
#include "model/reward.hpp"
#include <string>
#include <utility>
#include <vector>

struct TreasureTier
{
    double minCr;
    double maxCr;
    std::string goldDice;
    std::string silverDice;
    std::string copperDice;
    int itemDropChancePercent;
    std::vector<std::pair<std::string, std::string>> itemTable;
};

class LootGenerator
{
private:
    std::vector<TreasureTier> m_treasureTable;

public:
    LootGenerator();

    void AddTreasureTier(TreasureTier tier);
    Reward GenerateLoot(const EnemyCreature& enemy) const;
};
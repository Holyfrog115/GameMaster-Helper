#pragma once
#include "engine/bestiary.hpp"
#include "model/enemycreature.hpp"
#include "model/party.hpp"
#include <memory>
#include <string>
#include <vector>

enum class CombatDifficulty
{
    Easy,
    Medium,
    Hard,
    Deadly
};

std::string CombatDifficultyToString(CombatDifficulty difficulty);
CombatDifficulty ParseCombatDifficulty(const std::string& raw);

class EncounterGenerator
{
private:
    int m_simulations = 1000;

    static double GetDifficultyMultiplier(CombatDifficulty difficulty);
    static double EvaluateEnemyPower(const EnemyCreature& enemy);
    static double GetTargetWinChance(CombatDifficulty difficulty);
    double SimulateCombatRuns(const Party& party, const std::vector<std::shared_ptr<EnemyCreature>>& enemies,
                              int runs) const;

public:
    explicit EncounterGenerator(int simulations = 1000);

    int GetSimulations() const
    {
        return m_simulations;
    }

    void SetSimulations(int simulations);

    std::vector<std::shared_ptr<EnemyCreature>> GenerateEncounter(const Party& party, const Bestiary& bestiary,
                                                                  CombatDifficulty difficulty) const;

    double SimulateCombat(const Party& party, const std::vector<std::shared_ptr<EnemyCreature>>& enemies) const;
};
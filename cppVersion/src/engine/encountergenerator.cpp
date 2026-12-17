#include "engine/encountergenerator.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "engine/turntracker.hpp"
#include "model/ability.hpp"
#include "model/playercharacter.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

std::string CombatDifficultyToString(CombatDifficulty difficulty)
{
    switch (difficulty)
    {
    case CombatDifficulty::Easy:
        return "Лёгкая";
    case CombatDifficulty::Medium:
        return "Средняя";
    case CombatDifficulty::Hard:
        return "Сложная";
    case CombatDifficulty::Deadly:
        return "Смертельная";
    }
    return "Средняя";
}

CombatDifficulty ParseCombatDifficulty(const std::string& raw)
{
    std::string key = LowerString(raw);
    if (key == "easy" || key == "лёгкая" || key == "легкая")
    {
        return CombatDifficulty::Easy;
    }
    if (key == "medium" || key == "средняя")
    {
        return CombatDifficulty::Medium;
    }
    if (key == "hard" || key == "сложная")
    {
        return CombatDifficulty::Hard;
    }
    if (key == "deadly" || key == "смертельная")
    {
        return CombatDifficulty::Deadly;
    }

    throw InvalidStatException("Неизвестная сложность боя: \"" + raw +
                               "\". Доступно: легкая, средняя, сложная, смертельная.");
}

EncounterGenerator::EncounterGenerator(int simulations)
{
    SetSimulations(simulations);
}

void EncounterGenerator::SetSimulations(int simulations)
{
    if (simulations < 1)
    {
        throw InvalidStatException("Количество симуляций должно быть >= 1.");
    }
    m_simulations = simulations;
}

double EncounterGenerator::GetDifficultyMultiplier(CombatDifficulty difficulty)
{
    switch (difficulty)
    {
    case CombatDifficulty::Easy:
        return 0.45;
    case CombatDifficulty::Medium:
        return 0.70;
    case CombatDifficulty::Hard:
        return 1.00;
    case CombatDifficulty::Deadly:
        return 1.35;
    }
    return 1.0;
}

double EncounterGenerator::EvaluateEnemyPower(const EnemyCreature& enemy)
{
    double crPart = (enemy.GetChallengeRating() > 0.0) ? (enemy.GetChallengeRating() * 24.0) : 6.0;
    double hpPart = enemy.GetMaxHp() * 0.45;
    double acPart = (enemy.GetArmorClass() - 10) * 2.0;
    return std::max(4.0, crPart + hpPart + acPart);
}

double EncounterGenerator::GetTargetWinChance(CombatDifficulty difficulty)
{
    switch (difficulty)
    {
    case CombatDifficulty::Easy:
        return 85.0;
    case CombatDifficulty::Medium:
        return 65.0;
    case CombatDifficulty::Hard:
        return 42.0;
    case CombatDifficulty::Deadly:
        return 20.0;
    }
    return 65.0;
}

std::vector<std::shared_ptr<EnemyCreature>>
EncounterGenerator::GenerateEncounter(const Party& party, const Bestiary& bestiary, CombatDifficulty difficulty) const
{
    if (party.IsEmpty())
    {
        throw GameRuleException("Невозможно подобрать противников: отряд персонажей пуст.");
    }
    if (party.IsDefeated())
    {
        throw GameRuleException("Невозможно подобрать противников: все персонажи в отряде мертвы или без сознания.");
    }

    struct Candidate
    {
        std::string key;
        const EnemyCreature* proto;
        double power;
    };

    std::vector<Candidate> allEnemies;
    for (const std::string& key : bestiary.GetKeys())
    {
        const BaseCreature* tmpl = bestiary.FindTemplate(key);
        if (const auto* enemy = dynamic_cast<const EnemyCreature*>(tmpl))
        {
            allEnemies.push_back(Candidate{key, enemy, EvaluateEnemyPower(*enemy)});
        }
    }

    if (allEnemies.empty())
    {
        throw GameRuleException("В бестиарии нет шаблонов противников для подбора.");
    }

    auto aliveMembers  = party.GetAliveMembers();
    double partyCount  = static_cast<double>(aliveMembers.size());
    double totalBudget = party.CalculateAveragePower() * partyCount * GetDifficultyMultiplier(difficulty);
    double minUnitCost = totalBudget * 0.12;

    std::vector<Candidate> suitable;
    for (const auto& cand : allEnemies)
    {
        if (cand.power <= totalBudget * 1.15 && cand.power >= minUnitCost * 0.5)
        {
            suitable.push_back(cand);
        }
    }

    if (suitable.empty())
    {
        throw GameRuleException("Не удалось подобрать подходящих противников для сложности \"" +
                                CombatDifficultyToString(difficulty) + "\". Попробуйте изменить сложность.");
    }

    double targetWin = GetTargetWinChance(difficulty);
    std::vector<std::shared_ptr<EnemyCreature>> bestGroup;
    double bestDistance = 1000.0;

    constexpr int maxAttempts        = 12;
    constexpr std::size_t maxEnemies = 5;
    int probeRuns                    = std::min(m_simulations, 80);

    for (int attempt = 0; attempt < maxAttempts; ++attempt)
    {
        std::vector<std::string> chosenKeys;
        double remainingBudget = totalBudget;

        while (chosenKeys.size() < maxEnemies)
        {
            std::vector<Candidate> affordable;
            for (const auto& cand : suitable)
            {
                if (cand.power <= remainingBudget * 1.05)
                {
                    affordable.push_back(cand);
                }
            }

            if (affordable.empty())
            {
                break;
            }

            int idx               = RollDice(1, static_cast<int>(affordable.size())) - 1;
            const Candidate& pick = affordable[static_cast<std::size_t>(idx)];
            chosenKeys.push_back(pick.key);
            remainingBudget -= pick.power;

            if (remainingBudget < totalBudget * 0.2)
            {
                break;
            }
        }

        if (chosenKeys.empty())
        {
            auto cheapestIt = std::ranges::min_element(suitable, [](const Candidate& a, const Candidate& b)
                                                       { return a.power < b.power; });
            chosenKeys.push_back(cheapestIt->key);
        }

        std::map<std::string, int> totalPerKey;
        for (const std::string& key : chosenKeys)
        {
            ++totalPerKey[key];
        }

        std::map<std::string, int> currentIndexPerKey;
        std::vector<std::shared_ptr<EnemyCreature>> candidateGroup;
        candidateGroup.reserve(chosenKeys.size());

        for (const std::string& key : chosenKeys)
        {
            std::unique_ptr<BaseCreature> spawned = bestiary.Spawn(key);
            auto* rawEnemy                        = dynamic_cast<EnemyCreature*>(spawned.get());
            if (rawEnemy == nullptr)
            {
                continue;
            }
            spawned.release();
            std::shared_ptr<EnemyCreature> enemyPtr(rawEnemy);

            if (totalPerKey[key] > 1)
            {
                int num = ++currentIndexPerKey[key];
                enemyPtr->SetName(enemyPtr->GetName() + " #" + std::to_string(num));
            }

            candidateGroup.push_back(std::move(enemyPtr));
        }

        double winChance = SimulateCombatRuns(party, candidateGroup, probeRuns);
        double distance  = std::abs(winChance - targetWin);

        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestGroup    = std::move(candidateGroup);
        }

        if (distance <= 7.0)
        {
            break;
        }
    }

    return bestGroup;
}

double EncounterGenerator::SimulateCombat(const Party& party,
                                          const std::vector<std::shared_ptr<EnemyCreature>>& enemies) const
{
    return SimulateCombatRuns(party, enemies, m_simulations);
}

double EncounterGenerator::SimulateCombatRuns(const Party& party,
                                              const std::vector<std::shared_ptr<EnemyCreature>>& enemies,
                                              int runs) const
{
    if (runs < 1 || party.IsEmpty() || party.IsDefeated())
    {
        return 0.0;
    }
    if (enemies.empty())
    {
        return 100.0;
    }

    int partyWins = 0;

    for (int sim = 0; sim < runs; ++sim)
    {
        Party simParty = party.Clone();
        std::vector<std::shared_ptr<EnemyCreature>> simEnemies;
        simEnemies.reserve(enemies.size());
        for (const auto& enemy : enemies)
        {
            if (enemy != nullptr)
            {
                simEnemies.push_back(std::make_shared<EnemyCreature>(*enemy));
            }
        }

        TurnTracker<BaseCreature> tracker{"Симуляция", 1};
        for (const auto& hero : simParty.GetMembers())
        {
            if (!hero->IsDefeated())
            {
                tracker.Add(hero, hero->RollInitiative());
            }
        }
        for (const auto& enemy : simEnemies)
        {
            if (!enemy->IsDefeated())
            {
                tracker.Add(enemy, enemy->RollInitiative());
            }
        }

        if (tracker.IsEmpty())
        {
            continue;
        }

        tracker.StartCombat();
        std::map<const BaseCreature*, int> healsUsed;

        constexpr int maxSimulationRounds = 50;
        while (tracker.IsActive() && tracker.GetRound() <= maxSimulationRounds)
        {
            bool allEnemiesDead = std::ranges::all_of(simEnemies, [](const std::shared_ptr<EnemyCreature>& e)
                                                      { return e->IsDefeated(); });
            if (allEnemiesDead)
            {
                ++partyWins;
                break;
            }

            if (simParty.IsDefeated())
            {
                break;
            }

            auto actor = tracker.GetCurrentActor();
            if (actor == nullptr)
            {
                break;
            }

            auto* heroActor = dynamic_cast<PlayerCharacter*>(actor.get());
            if (heroActor != nullptr && heroActor->GetCurrentHp() == 0 && !heroActor->IsDefeated())
            {
                heroActor->TakeTurn();
            }
            else if (actor->CanAct())
            {
                const auto& abilities = actor->GetAbilities();

                std::optional<std::size_t> healIdx;
                std::optional<std::size_t> attackIdx;
                for (std::size_t i = 0; i < abilities.size(); ++i)
                {
                    if (!healIdx.has_value() && dynamic_cast<const HealAbility*>(abilities[i].get()) != nullptr)
                    {
                        healIdx = i;
                    }
                    if (!attackIdx.has_value() && dynamic_cast<const AttackAbility*>(abilities[i].get()) != nullptr)
                    {
                        attackIdx = i;
                    }
                }

                bool acted = false;

                if (healIdx.has_value())
                {
                    bool requiresSlot = abilities[*healIdx]->RequiresSlot();
                    int healLimit     = requiresSlot ? 2 : 1;

                    if (healsUsed[actor.get()] < healLimit)
                    {
                        std::shared_ptr<BaseCreature> woundedAlly;
                        if (!requiresSlot)
                        {
                            if (actor->GetCurrentHp() < actor->GetMaxHp() / 2)
                            {
                                woundedAlly = actor;
                            }
                        }
                        else if (heroActor != nullptr)
                        {
                            for (const auto& ally : simParty.GetMembers())
                            {
                                if (!ally->IsDefeated() && ally->GetCurrentHp() < ally->GetMaxHp() / 2)
                                {
                                    if (woundedAlly == nullptr || ally->GetCurrentHp() < woundedAlly->GetCurrentHp())
                                    {
                                        woundedAlly = ally;
                                    }
                                }
                            }
                        }
                        else
                        {
                            for (const auto& ally : simEnemies)
                            {
                                if (!ally->IsDefeated() && ally->GetCurrentHp() < ally->GetMaxHp() / 2)
                                {
                                    if (woundedAlly == nullptr || ally->GetCurrentHp() < woundedAlly->GetCurrentHp())
                                    {
                                        woundedAlly = ally;
                                    }
                                }
                            }
                        }

                        if (woundedAlly != nullptr)
                        {
                            try
                            {
                                actor->UseAbility(*healIdx, *woundedAlly);
                                ++healsUsed[actor.get()];
                                acted = true;
                            }
                            catch (const GameRuleException&)
                            {
                            }
                        }
                    }
                }

                if (!acted)
                {
                    std::shared_ptr<BaseCreature> target;
                    if (heroActor != nullptr)
                    {
                        std::vector<std::shared_ptr<EnemyCreature>> aliveEnemies;
                        for (const auto& e : simEnemies)
                        {
                            if (!e->IsDefeated())
                            {
                                aliveEnemies.push_back(e);
                            }
                        }
                        if (!aliveEnemies.empty())
                        {
                            auto weakestIt =
                                std::ranges::min_element(aliveEnemies, [](const std::shared_ptr<EnemyCreature>& a,
                                                                          const std::shared_ptr<EnemyCreature>& b)
                                                         { return a->GetCurrentHp() < b->GetCurrentHp(); });
                            target = *weakestIt;
                        }
                    }
                    else
                    {
                        auto consciousHeroes = simParty.GetAliveMembers();
                        if (!consciousHeroes.empty())
                        {
                            int idx = RollDice(1, static_cast<int>(consciousHeroes.size())) - 1;
                            target  = consciousHeroes[static_cast<std::size_t>(idx)];
                        }
                        else
                        {
                            for (const auto& h : simParty.GetMembers())
                            {
                                if (!h->IsDefeated())
                                {
                                    target = h;
                                    break;
                                }
                            }
                        }
                    }

                    if (target != nullptr)
                    {
                        if (attackIdx.has_value())
                        {
                            try
                            {
                                actor->UseAbility(*attackIdx, *target);
                            }
                            catch (const GameRuleException&)
                            {
                            }
                        }
                        else
                        {
                            int attackRoll = RollD20() + actor->CalculateModifier("str") + actor->GetProficiencyBonus();
                            if (attackRoll >= target->GetArmorClass())
                            {
                                int dmg = std::max(1, RollDice(1, 6) + actor->CalculateModifier("str"));
                                target->TakeDamage(dmg);
                            }
                        }
                    }
                }
            }

            allEnemiesDead = std::ranges::all_of(simEnemies, [](const std::shared_ptr<EnemyCreature>& e)
                                                 { return e->IsDefeated(); });
            if (allEnemiesDead)
            {
                ++partyWins;
                break;
            }
            if (simParty.IsDefeated())
            {
                break;
            }

            tracker.NextTurn();
        }
    }

    return 100.0 * static_cast<double>(partyWins) / static_cast<double>(runs);
}
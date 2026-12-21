#pragma once
#include "engine/bestiary.hpp"
#include "engine/encountergenerator.hpp"
#include "engine/lootgenerator.hpp"
#include "engine/turntracker.hpp"
#include "model/damagetype.hpp"
#include "model/enemycreature.hpp"
#include "model/party.hpp"
#include "model/playercharacter.hpp"
#include "model/reward.hpp"
#include <memory>
#include <string>
#include <vector>

class GameSession
{
private:
    Party m_party;
    Bestiary m_bestiary;
    std::vector<std::shared_ptr<EnemyCreature>> m_preparedEnemies;
    TurnTracker<BaseCreature> m_tracker;
    EncounterGenerator m_encounterGenerator;
    LootGenerator m_lootGenerator;
    std::vector<Reward> m_pendingRewards;

    void InitializeDefaultBestiary();
    static void AssignDefaultHeroAbilities(PlayerCharacter& hero);
    bool IsEnemyNameTaken(const std::string& name) const;
    std::string MakeUniqueEnemyName(const std::string& baseName) const;
    std::shared_ptr<BaseCreature> FindCombatant(const std::string& name) const;
    std::shared_ptr<BaseCreature> ResolveTarget(const std::string& target) const;
    std::string EvaluateBattleOutcome();
    std::shared_ptr<BaseCreature> ResolveAnyTarget(const std::string& target) const;

public:
    GameSession();
    bool IsBattleActive() const;
    bool HasBestiaryKey(const std::string& key) const;

    // Подготовка отряда и бестиария
    std::string LoadDemoPreset();
    std::string CreateParty(const std::string& name);
    std::string AddHero(const std::string& name, const std::string& characterClass, int level, int maxHp,
                        int armorClass, int str = 12, int dex = 12, int con = 12, int intel = 10, int wis = 10,
                        int cha = 10);
    std::string RemoveHero(const std::string& name);
    std::string ClearParty();
    std::string ReviveHero(const std::string& name, int hp = 1);
    std::string ReviveAll(int hp = 1);
    std::string GetPartySummary() const;
    std::string GetBestiarySummary() const;

    // Подбор противников и симуляция
    std::string GenerateEncounter(CombatDifficulty difficulty);
    std::string SimulateEncounter() const;
    std::string AddEnemyFromBestiary(const std::string& key, const std::string& customName = "",
                                     int customInitiative = -1);
    std::string AddCustomEnemy(const std::string& name, int maxHp, int armorClass, double cr, int xpReward,
                               const std::string& type = "Монстр", const std::string& attackDice = "1d8",
                               DamageType damageType = DamageType::Slashing, int customInitiative = -1);
    std::string RegisterBestiaryEnemy(const std::string& key, const std::string& name, const std::string& type,
                                      int maxHp, int armorClass, double cr, int xpReward, const std::string& attackName,
                                      const std::string& attackDice, DamageType damageType,
                                      const std::string& attackStat = "str", int str = 12, int dex = 12, int con = 12,
                                      int intel = 10, int wis = 10, int cha = 10);
    std::string RemovePreparedEnemy(const std::string& name);
    std::string ClearPreparedEnemies();
    std::string GetPreparedEnemiesSummary() const;

    // Управление боем
    std::string StartBattle(const std::string& encounterName = "Боевое столкновение");
    std::string GetBattleStatus() const;
    std::string GetCurrentActorAbilities() const;
    std::string UseCurrentActorAbility(std::size_t oneBasedIndex, const std::string& targetName);
    std::string RollCurrentActorDeathSave();
    std::string ApplyCondition(const std::string& targetName, const std::string& conditionName, int durationRounds,
                               bool blocksActions);
    std::string NextTurn();
    std::string EndBattle();
    std::string GetCombatLog() const;
    std::string GetBattleExtremes() const;
    std::string ApplyDirectDamage(const std::string& targetName, int amount,
                                  DamageType damageType = DamageType::Bludgeoning);
    std::string ApplyDirectHeal(const std::string& targetName, int amount);
    std::string GetPrompt() const;
};
#pragma once
#include "common/coins.hpp"
#include "common/exceptions.hpp"
#include "model/basecreature.hpp"
#include <string>

class Party;

class PlayerCharacter final : public BaseCreature
{
private:
    int m_level;
    int m_successfulSavingThrows = 0;
    int m_failedSavingThrows     = 0;
    int m_xp                     = 0;
    std::string m_class;
    Coins m_wallet = Coins();

public:
    PlayerCharacter(int str, int dex, int con, int intelligence, int wis, int cha, const std::string& name, int level,
                    int maxHp, const std::string& characterClass, int armorClass = 10);
    PlayerCharacter();

    std::unique_ptr<BaseCreature> Clone() const override;

    int GetProficiencyBonus() const override
    {
        return 2 + (m_level - 1) / 4;
    }

    int GetLevel() const
    {
        return m_level;
    }

    std::string GetClass() const
    {
        return m_class;
    }

    const Coins& GetWallet() const
    {
        return m_wallet;
    }

    int GetXp() const
    {
        return m_xp;
    }

    int GetSuccessfulSavingThrows() const
    {
        return m_successfulSavingThrows;
    }

    int GetFailedSavingThrows() const
    {
        return m_failedSavingThrows;
    }

    bool IsUnconscious() const
    {
        return !IsDefeated() && GetCurrentHp() == 0;
    }

    int GetXpToNextLevel() const
    {
        if (m_level >= 20)
        {
            return 0;
        }
        return (m_level * 300) - m_xp;
    }

    void SetLevel(int level)
    {
        if (level < 1 || level > 20)
        {
            throw InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
        }
        m_level = level;
    }

    void SetClass(const std::string& characterClass)
    {
        m_class = characterClass;
    }

    void LevelUp();
    void PrintInfo() const override;
    void TakeTurn() override;
    std::string RollDeathSavingThrow();
    void LeaveParty(Party& party);
    void PrintCategory() const;
    int TakeDamage(int damage, DamageType type = DamageType::Bludgeoning) override;
    int Heal(int heal) override;
    void Revive(int hp = 1);
    void ForceDefeat();
    void AddCoins(Coins amount);
    void SpendCoins(Coins amount);
    bool operator==(const PlayerCharacter& other) const;
    std::string Describe() const override;
    void AddXp(int amount);
};
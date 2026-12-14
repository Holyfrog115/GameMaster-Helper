#pragma once
#include "basecreature.hpp"
#include "coins.hpp"
#include "exceptions.hpp"
#include <iostream>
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
                    int maxHp, const std::string& characterClass);
    PlayerCharacter();
    PlayerCharacter(const PlayerCharacter& other);
    PlayerCharacter(PlayerCharacter&& other) noexcept = default;
    PlayerCharacter& operator=(const PlayerCharacter& other);
    PlayerCharacter& operator=(PlayerCharacter&& other) noexcept = default;
    ~PlayerCharacter() noexcept override;

    std::unique_ptr<BaseCreature> Clone() const override;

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
        else
        {
            m_level = level;
        }
    }

    void SetClass(const std::string& characterClass)
    {
        m_class = characterClass;
    }

    void LevelUp();
    int CalculateCarryingCapacity() const;
    void PrintInfo() const override;
    void TakeTurn() override;
    void LeaveParty(Party& party);
    void PrintCategory() const;
    void TakeDamage(int damage) override;
    void AddCoins(Coins amount);
    void SpendCoins(Coins amount);
    bool operator==(const PlayerCharacter& other) const;
    std::string Describe() const override;
    void AddXp(int amount);
};
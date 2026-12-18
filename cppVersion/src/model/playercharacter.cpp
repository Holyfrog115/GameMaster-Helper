#include "model/playercharacter.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "model/party.hpp"
#include <iostream>
#include <memory>
#include <string>

PlayerCharacter::PlayerCharacter(int str, int dex, int con, int intelligence, int wis, int cha, const std::string& name,
                                 int level, int maxHp, const std::string& characterClass, int armorClass)
    : BaseCreature{name, maxHp, str, dex, con, intelligence, wis, cha, armorClass}
    , m_xp{0}
    , m_class{characterClass}
{
    if (level < 1 || level > 20)
    {
        throw InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
    }
    m_level = level;
}

PlayerCharacter::PlayerCharacter()
    : PlayerCharacter(10, 10, 10, 10, 10, 10, "", 1, 1, "", 10)
{
}

std::unique_ptr<BaseCreature> PlayerCharacter::Clone() const
{
    return std::make_unique<PlayerCharacter>(*this);
}

void PlayerCharacter::LevelUp()
{
    if (m_level >= 20)
    {
        throw GameRuleException("Достигнут максимальный уровень персонажа (20).");
    }
    ++m_level;
}

void PlayerCharacter::LeaveParty(Party& party)
{
    party.RemoveCharacter(this);
}

void PlayerCharacter::PrintInfo() const
{
    BaseCreature::PrintInfo();
    std::cout << " - Класс: " << m_class << "\n";
    std::cout << " - Уровень: " << m_level << "\n";
    std::cout << " - Бонус мастерства: +" << GetProficiencyBonus() << "\n";
    std::cout << " - Характеристики:\n";
    m_attributes.PrintAttributes();
}

std::string PlayerCharacter::RollDeathSavingThrow()
{
    if (IsDefeated())
    {
        throw DeadCreatureException(GetName());
    }
    if (GetCurrentHp() > 0)
    {
        throw GameRuleException("Спасбросок от смерти не требуется: у персонажа \"" + GetName() + "\" > 0 HP.");
    }

    int roll = RollD20();
    if (roll >= 10)
    {
        ++m_successfulSavingThrows;
        if (m_successfulSavingThrows >= 3)
        {
            Heal(1);
            return GetName() + ": спасбросок " + std::to_string(roll) + " (успех 3/3) — персонаж стабилизировался.";
        }
        return GetName() + ": спасбросок " + std::to_string(roll) + " (успех " +
               std::to_string(m_successfulSavingThrows) + "/3).";
    }

    ++m_failedSavingThrows;
    if (m_failedSavingThrows >= 3)
    {
        m_isDefeated = true;
        return GetName() + ": спасбросок " + std::to_string(roll) + " (провал 3/3) — персонаж погиб.";
    }
    return GetName() + ": спасбросок " + std::to_string(roll) + " (провал " + std::to_string(m_failedSavingThrows) +
           "/3).";
}

void PlayerCharacter::TakeTurn()
{
    if (IsDefeated())
    {
        return;
    }
    if (GetCurrentHp() == 0)
    {
        RollDeathSavingThrow();
        return;
    }

    m_successfulSavingThrows = 0;
    m_failedSavingThrows     = 0;
}

void PlayerCharacter::PrintCategory() const
{
    std::cout << "Категория: Персонаж игрока (" << m_class << ")\n";
}

int PlayerCharacter::TakeDamage(int damage, DamageType type)
{
    if (IsDefeated())
    {
        throw DeadCreatureException(GetName());
    }
    if (damage < 0)
    {
        throw InvalidStatException("Значение урона не может быть отрицательным.");
    }

    if (GetCurrentHp() == 0)
    {
        if (damage > 0)
        {
            ++m_failedSavingThrows;
            if (m_failedSavingThrows >= 3)
            {
                m_isDefeated = true;
            }
        }
        return 0;
    }

    return BaseCreature::TakeDamage(damage, type);
}

int PlayerCharacter::Heal(int heal)
{
    int restored = BaseCreature::Heal(heal);
    if (GetCurrentHp() > 0)
    {
        m_successfulSavingThrows = 0;
        m_failedSavingThrows     = 0;
    }
    return restored;
}

void PlayerCharacter::Revive(int hp)
{
    if (hp < 1)
    {
        throw InvalidStatException("Количество здоровья при воскрешении должно быть >= 1.");
    }
    m_isDefeated             = false;
    m_successfulSavingThrows = 0;
    m_failedSavingThrows     = 0;
    ClearConditions();
    SetCurrentHp(hp);
}

void PlayerCharacter::ForceDefeat()
{
    SetCurrentHp(0);
    m_isDefeated = true;
}

bool PlayerCharacter::operator==(const PlayerCharacter& other) const
{
    return GetName() == other.GetName() && GetCurrentHp() == other.GetCurrentHp() && GetMaxHp() == other.GetMaxHp() &&
           GetArmorClass() == other.GetArmorClass() && m_attributes == other.m_attributes &&
           m_level == other.GetLevel() && IsDefeated() == other.IsDefeated() && m_class == other.GetClass() &&
           m_wallet == other.m_wallet;
}

std::string PlayerCharacter::Describe() const
{
    std::string status;
    if (IsDefeated())
    {
        status = ", Мертв";
    }
    else if (GetCurrentHp() == 0)
    {
        status = ", Без сознания";
    }

    return "Персонаж игрока: " + GetName() + " (" + m_class + ", ур. " + std::to_string(m_level) +
           ", КЗ: " + std::to_string(GetArmorClass()) + ", HP: " + std::to_string(GetCurrentHp()) + "/" +
           std::to_string(GetMaxHp()) + status + ")";
}

void PlayerCharacter::AddCoins(Coins amount)
{
    if (amount < Coins{})
    {
        throw InvalidStatException("Сумма пополнения не может быть отрицательной.");
    }
    m_wallet += amount;
}

void PlayerCharacter::SpendCoins(Coins amount)
{
    if (amount < Coins{})
    {
        throw InvalidStatException("Сумма списания не может быть отрицательной.");
    }
    if (m_wallet < amount)
    {
        throw GameRuleException("Недостаточно монет в кошельке персонажа \"" + GetName() + "\".");
    }
    m_wallet -= amount;
}

void PlayerCharacter::AddXp(int amount)
{
    if (amount < 0)
    {
        throw InvalidStatException("Количество опыта не может быть отрицательным.");
    }

    m_xp += amount;
    while (m_level < 20 && m_xp >= m_level * 300)
    {
        m_xp -= m_level * 300;
        LevelUp();
    }
}
#include "enemycreature.hpp"
#include "exceptions.hpp"
#include <iostream>
#include <sstream>
#include <string>

EnemyCreature::EnemyCreature(int str, int dex, int con, int intelligence, int wis, int cha, const std::string& name,
                             int maxHp, double challengeRating, int xpReward, const std::string& type, int armorClass)
    : BaseCreature{name, maxHp, str, dex, con, intelligence, wis, cha, armorClass}
    , m_type{type}
{
    if (challengeRating < 0)
    {
        throw InvalidStatException("Уровень опасности существа не может быть < 0.");
    }
    if (xpReward < 0)
    {
        throw InvalidStatException("Количество опыта за победу над существом не может быть < 0.");
    }

    m_challengeRating = challengeRating;
    m_xpReward        = xpReward;
}

EnemyCreature::EnemyCreature()
    : EnemyCreature(10, 10, 10, 10, 10, 10, "", 1, 0, 0, "", 10)
{
}

std::unique_ptr<BaseCreature> EnemyCreature::Clone() const
{
    return std::make_unique<EnemyCreature>(*this);
}

void EnemyCreature::PrintInfo() const
{
    std::string name = GetName();
    if (name.length() > 64)
    {
        name = name.substr(0, 64) + "...";
    }
    std::cout << " - Существо: " << name << "\n";
    std::cout << " - Класс защиты (КЗ): " << GetArmorClass() << "\n";
    std::cout << " - Максимальное здоровье: " << GetMaxHp() << "\n";
    std::cout << " - Текущее здоровье: " << GetCurrentHp() << "\n";
    std::cout << " - Тип существа: " << m_type << "\n";
    std::cout << " - Уровень опасности: " << m_challengeRating << "\n";
    std::cout << " - Награда за победу: " << m_xpReward << " опыта\n";
    std::cout << " - Характеристики:\n";
    m_attributes.PrintAttributes();
}

void EnemyCreature::TakeTurn()
{
    if (GetCurrentHp() == 0)
    {
        m_isDefeated = true;
    }
}

std::string EnemyCreature::GetLootDescription() const
{
    return "Награды за победу над " + GetName() + ":\n" + " - " + std::to_string(GetGoldReward()) + " золота\n" +
           " - " + std::to_string(GetXpReward()) + " опыта\n";
}

bool EnemyCreature::operator==(const EnemyCreature& other) const
{
    return GetName() == other.GetName() && GetCurrentHp() == other.GetCurrentHp() && GetMaxHp() == other.GetMaxHp() &&
           GetArmorClass() == other.GetArmorClass() && m_attributes == other.m_attributes &&
           m_challengeRating == other.GetChallengeRating() && m_xpReward == other.GetXpReward() &&
           m_type == other.GetType();
}

std::string EnemyCreature::Describe() const
{
    std::ostringstream oss;
    oss << "Вражеское существо: " << GetName() << " (" << m_type << ", CR: " << m_challengeRating
        << ", КЗ: " << GetArmorClass() << ", XP: " << m_xpReward << ", HP: " << GetCurrentHp() << "/" << GetMaxHp()
        << (IsDefeated() ? ", Мертв" : "") << ")";

    return oss.str();
}

int EnemyCreature::TakeDamage(int damage)
{
    if (IsDefeated())
    {
        throw DeadCreatureException(GetName());
    }
    int actual = BaseCreature::TakeDamage(damage);
    if (GetCurrentHp() == 0)
    {
        m_isDefeated = true;
    }
    return actual;
}
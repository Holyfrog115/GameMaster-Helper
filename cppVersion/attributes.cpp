#include "attributes.hpp"
#include "exceptions.hpp"
#include "utility.hpp"
#include <iomanip>
#include <iostream>
#include <string>

Attributes::Attributes(int strength, int dexterity, int constitution, int intelligence, int wisdom, int charisma)
    : m_scores{ValidAttribute(strength),     ValidAttribute(dexterity), ValidAttribute(constitution),
               ValidAttribute(intelligence), ValidAttribute(wisdom),    ValidAttribute(charisma)}
{
    std::cout << "Объект класса Attributes был создан\n";
}

Attributes::~Attributes() noexcept
{
    std::cout << "Объект класса Attributes был удален\n";
}

// Get методы

int Attributes::GetStrength() const
{
    return m_scores[STR];
}

int Attributes::GetDexterity() const
{
    return m_scores[DEX];
}

int Attributes::GetConstitution() const
{
    return m_scores[CON];
}

int Attributes::GetIntelligence() const
{
    return m_scores[INT];
}

int Attributes::GetWisdom() const
{
    return m_scores[WIS];
}

int Attributes::GetCharisma() const
{
    return m_scores[CHA];
}

const std::array<int, 6>& Attributes::GetScores() const
{
    return m_scores;
}

// Set методы

void Attributes::SetStrength(int strength)
{
    m_scores[STR] = ValidAttribute(strength);
}

void Attributes::SetDexterity(int dexterity)
{
    m_scores[DEX] = ValidAttribute(dexterity);
}

void Attributes::SetConstitution(int constitution)
{
    m_scores[CON] = ValidAttribute(constitution);
}

void Attributes::SetIntelligence(int intelligence)
{
    m_scores[INT] = ValidAttribute(intelligence);
}

void Attributes::SetWisdom(int wisdom)
{
    m_scores[WIS] = ValidAttribute(wisdom);
}

void Attributes::SetCharisma(int charisma)
{
    m_scores[CHA] = ValidAttribute(charisma);
}

int Attributes::CalculateModifier(std::string attribute) const
{
    std::string loweredString = LowerString(attribute);
    if (loweredString == "strength" || loweredString == "str")
    {
        return (m_scores[STR] - 10) / 2;
    }
    if (loweredString == "dexterity" || loweredString == "dex")
    {
        return (m_scores[DEX] - 10) / 2;
    }
    if (loweredString == "constitution" || loweredString == "con")
    {
        return (m_scores[CON] - 10) / 2;
    }
    if (loweredString == "intelligence" || loweredString == "int")
    {
        return (m_scores[INT] - 10) / 2;
    }
    if (loweredString == "wisdom" || loweredString == "wis")
    {
        return (m_scores[WIS] - 10) / 2;
    }
    if (loweredString == "charisma" || loweredString == "cha")
    {
        return (m_scores[CHA] - 10) / 2;
    }

    return 0;
}

int Attributes::CalculateCarryingCapacity() const
{
    return m_scores[STR] * 15;
}

int Attributes::ValidAttribute(int attribute) const
{
    if (attribute < 1 || attribute > 20)
    {
        throw InvalidStatException(
            "Значение характеристики должно быть от 1 до 20 (передано: " + std::to_string(attribute) + ").");
    }

    return attribute;
}

void Attributes::PrintAttributes() const
{
    std::cout << "+-----+-----+-----+-----+-----+-----+\n";
    std::cout << "| СИЛ | ЛОВ | ТЕЛ | ИНТ | МУД | ХАР |\n";
    std::cout << "+-----+-----+-----+-----+-----+-----+\n";
    std::cout << "| " << std::setw(3) << m_scores[STR] << " | " << std::setw(3) << m_scores[DEX] << " | "
              << std::setw(3) << m_scores[CON] << " | " << std::setw(3) << m_scores[INT] << " | " << std::setw(3)
              << m_scores[WIS] << " | " << std::setw(3) << m_scores[CHA] << " |\n";
    std::cout << "+-----+-----+-----+-----+-----+-----+\n";
}
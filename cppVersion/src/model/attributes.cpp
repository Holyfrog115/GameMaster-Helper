#include "model/attributes.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include <iomanip>
#include <iostream>
#include <string>

Attributes::Attributes(int strength, int dexterity, int constitution, int intelligence, int wisdom, int charisma)
    : m_scores{ValidAttribute(strength),     ValidAttribute(dexterity), ValidAttribute(constitution),
               ValidAttribute(intelligence), ValidAttribute(wisdom),    ValidAttribute(charisma)}
{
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
        return ScoreToModifier(m_scores[STR]);
    }
    if (loweredString == "dexterity" || loweredString == "dex")
    {
        return ScoreToModifier(m_scores[DEX]);
    }
    if (loweredString == "constitution" || loweredString == "con")
    {
        return ScoreToModifier(m_scores[CON]);
    }
    if (loweredString == "intelligence" || loweredString == "int")
    {
        return ScoreToModifier(m_scores[INT]);
    }
    if (loweredString == "wisdom" || loweredString == "wis")
    {
        return ScoreToModifier(m_scores[WIS]);
    }
    if (loweredString == "charisma" || loweredString == "cha")
    {
        return ScoreToModifier(m_scores[CHA]);
    }

    return 0;
}

int Attributes::ValidAttribute(int attribute)
{
    if (attribute < 1 || attribute > 20)
    {
        throw InvalidStatException(
            "Значение характеристики должно быть от 1 до 20 (передано: " + std::to_string(attribute) + ").");
    }

    return attribute;
}

int Attributes::ScoreToModifier(int score) const
{
    int diff = score - 10;
    return diff >= 0 ? diff / 2 : (diff - 1) / 2;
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
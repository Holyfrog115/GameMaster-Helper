#pragma once
#include <array>
#include <string>

class Attributes
{
private:
    enum StatIndex : std::size_t
    {
        STR = 0,
        DEX = 1,
        CON = 2,
        INT = 3,
        WIS = 4,
        CHA = 5
    };

    std::array<int, 6> m_scores{};

public:
    Attributes(int strength, int dexterity, int constitution, int intelligence, int wisdom, int charisma);
    ~Attributes() noexcept = default;

    int GetStrength() const;
    int GetDexterity() const;
    int GetConstitution() const;
    int GetIntelligence() const;
    int GetWisdom() const;
    int GetCharisma() const;
    const std::array<int, 6>& GetScores() const;

    void SetStrength(int strength);
    void SetDexterity(int dexterity);
    void SetConstitution(int constitution);
    void SetIntelligence(int intelligence);
    void SetWisdom(int wisdom);
    void SetCharisma(int charisma);

    int CalculateModifier(std::string attribute) const;
    static int ValidAttribute(int attribute);
    void PrintAttributes() const;
    int ScoreToModifier(int score) const;

    bool operator==(const Attributes& other) const = default;
};
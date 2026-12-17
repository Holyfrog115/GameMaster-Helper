#pragma once
#include <string>

class Condition
{
private:
    std::string m_name;
    int m_remainingRounds;
    bool m_blocksActions;

public:
    Condition(std::string name, int durationRounds, bool blocksActions = false);

    const std::string& GetName() const
    {
        return m_name;
    }

    int GetRemainingRounds() const
    {
        return m_remainingRounds;
    }

    bool BlocksActions() const
    {
        return m_blocksActions;
    }

    void DecreaseDuration();
    bool IsExpired() const;
    std::string Describe() const;

    bool operator==(const Condition& other) const = default;
};
#include "model/condition.hpp"
#include "common/exceptions.hpp"
#include <utility>

Condition::Condition(std::string name, int durationRounds, bool blocksActions)
    : m_name{std::move(name)}
    , m_remainingRounds{durationRounds}
    , m_blocksActions{blocksActions}
{
    if (m_name.empty())
    {
        throw InvalidStatException("Название состояния не может быть пустым.");
    }
    if (durationRounds < 1)
    {
        throw InvalidStatException("Длительность состояния должна быть >= 1 раунда.");
    }
}

void Condition::DecreaseDuration()
{
    if (m_remainingRounds > 0)
    {
        --m_remainingRounds;
    }
}

bool Condition::IsExpired() const
{
    return m_remainingRounds <= 0;
}

std::string Condition::Describe() const
{
    return m_name + " (" + std::to_string(m_remainingRounds) + " р." + (m_blocksActions ? ", блокирует действия" : "") +
           ")";
}
#include "model/reward.hpp"
#include "common/exceptions.hpp"
#include <sstream>
#include <utility>

Reward::Reward(Coins coins)
    : m_type{RewardType::Coins}
    , m_coins{coins}
{
    if (coins < Coins{})
    {
        throw InvalidStatException("Количество монет в награде не может быть отрицательным.");
    }
}

Reward::Reward(int xp)
    : m_type{RewardType::Experience}
    , m_xp{xp}
{
    if (xp < 0)
    {
        throw InvalidStatException("Количество опыта в награде не может быть отрицательным.");
    }
}

Reward::Reward(std::string itemName, std::string itemRarity)
    : m_type{RewardType::Item}
    , m_itemName{std::move(itemName)}
    , m_itemRarity{std::move(itemRarity)}
{
    if (m_itemName.empty())
    {
        throw InvalidStatException("Название предмета в награде не может быть пустым.");
    }
}

Reward::Reward(Coins coins, int xp, std::string itemName, std::string itemRarity)
    : m_type{RewardType::Mixed}
    , m_coins{coins}
    , m_xp{xp}
    , m_itemName{std::move(itemName)}
    , m_itemRarity{std::move(itemRarity)}
{
    if (coins < Coins{})
    {
        throw InvalidStatException("Количество монет в награде не может быть отрицательным.");
    }
    if (xp < 0)
    {
        throw InvalidStatException("Количество опыта в награде не может быть отрицательным.");
    }
}

std::string Reward::Describe() const
{
    std::ostringstream oss;
    oss << "Награда:";
    bool empty = true;

    if (m_xp > 0)
    {
        oss << "\n - Опыт: +" << m_xp << " XP";
        empty = false;
    }
    if (m_coins > Coins{})
    {
        oss << "\n - Монеты: " << m_coins;
        empty = false;
    }
    if (HasItem())
    {
        oss << "\n - Предмет: \"" << m_itemName << "\"";
        if (!m_itemRarity.empty())
        {
            oss << " [" << m_itemRarity << "]";
        }
        empty = false;
    }
    if (empty)
    {
        oss << " отсутствует";
    }

    return oss.str();
}
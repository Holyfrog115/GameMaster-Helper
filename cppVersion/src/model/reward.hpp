#pragma once
#include "common/coins.hpp"
#include <string>

enum class RewardType
{
    Coins,
    Experience,
    Item,
    Mixed
};

class Reward
{
private:
    RewardType m_type;
    Coins m_coins{};
    int m_xp = 0;
    std::string m_itemName{};
    std::string m_itemRarity{};

public:
    explicit Reward(Coins coins);
    explicit Reward(int xp);
    Reward(std::string itemName, std::string itemRarity);
    Reward(Coins coins, int xp, std::string itemName = "", std::string itemRarity = "");

    RewardType GetType() const
    {
        return m_type;
    }

    Coins GetCoins() const
    {
        return m_coins;
    }

    int GetXp() const
    {
        return m_xp;
    }

    const std::string& GetItemName() const
    {
        return m_itemName;
    }

    const std::string& GetItemRarity() const
    {
        return m_itemRarity;
    }

    bool HasItem() const
    {
        return !m_itemName.empty();
    }

    std::string Describe() const;
};
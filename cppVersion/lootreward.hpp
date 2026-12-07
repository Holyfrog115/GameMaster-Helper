#pragma once
#include "coins.hpp"
#include "playercharacter.hpp"
#include <iostream>
#include <string>
#include <variant>

struct CoinsReward
{
    Coins amount;
};

struct XpReward
{
    int experience;
};

struct ItemReward
{
    std::string name;
    std::string rarity;
};

using LootReward = std::variant<CoinsReward, XpReward, ItemReward>;

template <class... Handlers> struct Overloaded : Handlers...
{
    using Handlers::operator()...;
};

inline void ApplyLoot(PlayerCharacter& hero, const LootReward& reward)
{
    std::visit(Overloaded{[&hero](const CoinsReward& r)
                          {
                              hero.AddCoins(r.amount);
                              std::cout << hero.GetName() << " получает " << r.amount << " монет"
                                        << " (в кошельке: " << hero.GetWallet() << ")\n";
                          },
                          [&hero](const XpReward& r)
                          {
                              hero.AddXp(r.experience);
                              std::cout << hero.GetName() << " получает +" << r.experience << " XP (ур. "
                                        << hero.GetLevel();
                              if (hero.GetLevel() < 20)
                              {
                                  std::cout << ", до следующего уровня: " << hero.GetXpToNextLevel() << " XP)\n";
                              }
                          },
                          [&hero](const ItemReward& r)
                          { std::cout << hero.GetName() << " забирает \"" << r.name << "\" [" << r.rarity << "]\n"; }},
               reward);
}
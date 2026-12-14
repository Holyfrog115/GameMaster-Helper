#include "party.hpp"
#include "exceptions.hpp"
#include "playercharacter.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

Party::Party(std::string name)
    : m_name{std::move(name)}
{
}

Party::Party(std::shared_ptr<PlayerCharacter> character)
{
    AddCharacter(std::move(character));
}

Party::Party(const std::vector<std::shared_ptr<PlayerCharacter>>& characters)
{
    AddCharacter(characters);
}

void Party::AddCharacter(std::shared_ptr<PlayerCharacter> character)
{
    if (character != nullptr && std::find(m_members.begin(), m_members.end(), character) == m_members.end())
    {
        m_members.push_back(std::move(character));
    }
}

void Party::AddCharacter(const std::vector<std::shared_ptr<PlayerCharacter>>& characters)
{
    for (const std::shared_ptr<PlayerCharacter>& character : characters)
    {
        AddCharacter(character);
    }
}

void Party::RemoveCharacter(size_t index)
{
    if (index == 0 || (index - 1) >= m_members.size())
    {
        throw std::out_of_range("Некорректный номер участника группы.");
    }
    --index;
    m_members.erase(m_members.begin() + static_cast<std::ptrdiff_t>(index));
}

void Party::RemoveCharacter(const PlayerCharacter* character)
{
    std::erase_if(m_members,
                  [character](const std::shared_ptr<PlayerCharacter>& member) { return member.get() == character; });
}

int Party::CalcAvgLevel() const
{
    if (m_members.empty())
    {
        return 0;
    }

    int totalLevel = 0;
    for (const std::shared_ptr<PlayerCharacter>& character : m_members)
    {
        totalLevel += character->GetLevel();
    }

    return totalLevel / static_cast<int>(m_members.size());
}

void Party::PrintParty() const
{
    std::cout << "Отряд \"" << m_name << "\":\n";
    for (size_t i = 0; i < m_members.size(); ++i)
    {
        std::cout << i + 1 << ". " << m_members[i]->Describe() << "\n";
    }
}

bool Party::SearchCharacterByFullName(const std::string& name) const
{
    return std::ranges::any_of(m_members, [&name](const std::shared_ptr<PlayerCharacter>& member)
                               { return member->GetName() == name; });
}

bool Party::SearchCharacter(const std::string& name) const
{
    return std::ranges::any_of(m_members, [&name](const std::shared_ptr<PlayerCharacter>& member)
                               { return member->GetName().find(name) != std::string::npos; });
}

std::string Party::DistributeReward(const Reward& reward)
{
    if (m_members.empty())
    {
        throw GameRuleException("Невозможно распределить награду: в группе нет участников.");
    }

    std::ostringstream oss;
    oss << reward.Describe() << "\n";

    int count = static_cast<int>(m_members.size());
    if (reward.GetXp() > 0)
    {
        int xpPerMember = reward.GetXp() / count;
        for (const auto& member : m_members)
        {
            member->AddXp(xpPerMember);
        }
        oss << "Каждому участнику начислено: +" << xpPerMember << " XP\n";
    }

    if (reward.GetCoins() > Coins{})
    {
        Coins coinsPerMember = reward.GetCoins() / count;
        for (const auto& member : m_members)
        {
            member->AddCoins(coinsPerMember);
        }
        oss << "Каждому участнику выдано: " << coinsPerMember << "\n";
    }

    if (reward.HasItem())
    {
        auto alive = GetAliveMembers();
        oss << "Предмет \"" << reward.GetItemName() << "\" получает " << alive.front()->GetName() << "\n";
    }

    return oss.str();
}

void Party::SortByLevel()
{
    std::ranges::sort(m_members,
                      [](const std::shared_ptr<PlayerCharacter>& a, const std::shared_ptr<PlayerCharacter>& b)
                      { return a->GetLevel() > b->GetLevel(); });
}

std::vector<std::shared_ptr<PlayerCharacter>> Party::GetAliveMembers() const
{
    std::vector<std::shared_ptr<PlayerCharacter>> alive;
    std::ranges::copy_if(m_members, std::back_inserter(alive),
                         [](const std::shared_ptr<PlayerCharacter>& member) { return !member->IsDefeated(); });
    return alive;
}
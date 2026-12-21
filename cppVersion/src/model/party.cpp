#include "model/party.hpp"
#include "common/exceptions.hpp"
#include "model/playercharacter.hpp"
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

Party Party::Clone() const
{
    Party copy{m_name};
    for (const auto& member : m_members)
    {
        if (member != nullptr)
        {
            copy.AddCharacter(std::make_shared<PlayerCharacter>(*member));
        }
    }
    return copy;
}

void Party::AddCharacter(std::shared_ptr<PlayerCharacter> character)
{
    if (character == nullptr)
    {
        return;
    }
    if (std::ranges::find(m_members, character) != m_members.end())
    {
        return;
    }
    if (m_members.size() >= MAX_MEMBERS)
    {
        throw GameRuleException("Невозможно добавить персонажа: в отряде не может быть больше " +
                                std::to_string(MAX_MEMBERS) + " участников.");
    }

    m_members.push_back(std::move(character));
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

bool Party::RemoveCharacterByName(const std::string& name)
{
    auto count = std::erase_if(m_members, [&name](const std::shared_ptr<PlayerCharacter>& member)
                               { return member->GetName() == name; });
    return count > 0;
}

std::shared_ptr<PlayerCharacter> Party::FindMember(const std::string& name) const
{
    auto it = std::ranges::find_if(m_members, [&name](const std::shared_ptr<PlayerCharacter>& member)
                                   { return member->GetName() == name; });
    return (it != m_members.end()) ? *it : nullptr;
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

double Party::CalculateAveragePower() const
{
    if (m_members.empty())
    {
        return 0.0;
    }

    double totalPower = 0.0;
    for (const auto& member : m_members)
    {
        double memberPower =
            member->GetLevel() * 12.0 + member->GetMaxHp() * 0.5 + (member->GetArmorClass() - 10) * 2.0;
        totalPower += std::max(1.0, memberPower);
    }

    return totalPower / static_cast<double>(m_members.size());
}

bool Party::IsDefeated() const
{
    if (m_members.empty())
    {
        return true;
    }

    return std::ranges::all_of(m_members, [](const std::shared_ptr<PlayerCharacter>& member)
                               { return member->IsDefeated() || member->GetCurrentHp() <= 0; });
}

void Party::MarkAllDefeated()
{
    for (const auto& member : m_members)
    {
        member->ForceDefeat();
    }
}

void Party::ReviveAll(int hp)
{
    for (const auto& member : m_members)
    {
        if (member->IsDefeated() || member->GetCurrentHp() == 0)
        {
            member->Revive(hp);
        }
    }
}

bool Party::ReviveMember(const std::string& name, int hp)
{
    auto member = FindMember(name);
    if (member == nullptr)
    {
        return false;
    }
    member->Revive(hp);
    return true;
}

std::string Party::FormatParty() const
{
    std::ostringstream oss;
    oss << "Отряд \"" << m_name << "\"";
    if (m_members.empty())
    {
        oss << " пуст.";
        return oss.str();
    }

    oss << " (ср. уровень: " << CalcAvgLevel() << ", ср. сила: " << static_cast<int>(CalculateAveragePower()) << "):\n";
    for (size_t i = 0; i < m_members.size(); ++i)
    {
        oss << "  " << (i + 1) << ". " << m_members[i]->Describe() << "\n";
    }
    return oss.str();
}

void Party::PrintParty() const
{
    std::cout << FormatParty() << "\n";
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
        auto alive     = GetAliveMembers();
        auto recipient = alive.empty() ? m_members.front() : alive.front();
        oss << "Предмет \"" << reward.GetItemName() << "\" получает " << recipient->GetName() << "\n";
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
    std::ranges::copy_if(m_members, std::back_inserter(alive), [](const std::shared_ptr<PlayerCharacter>& member)
                         { return !member->IsDefeated() && member->GetCurrentHp() > 0; });
    return alive;
}
#pragma once
#include "model/playercharacter.hpp"
#include "model/reward.hpp"
#include <memory>
#include <string>
#include <vector>

class Party
{
private:
    std::string m_name = "Отряд искателей приключений";
    std::vector<std::shared_ptr<PlayerCharacter>> m_members;

public:
    static constexpr std::size_t MAX_MEMBERS = 10;

    Party() = default;
    explicit Party(std::string name);
    explicit Party(std::shared_ptr<PlayerCharacter> character);
    explicit Party(const std::vector<std::shared_ptr<PlayerCharacter>>& characters);
    ~Party() noexcept = default;

    const std::string& GetName() const
    {
        return m_name;
    }

    void SetName(std::string name)
    {
        m_name = std::move(name);
    }

    const std::vector<std::shared_ptr<PlayerCharacter>>& GetMembers() const
    {
        return m_members;
    }

    bool IsEmpty() const
    {
        return m_members.empty();
    }

    bool IsFull() const
    {
        return m_members.size() >= MAX_MEMBERS;
    }

    std::size_t Size() const
    {
        return m_members.size();
    }

    void Clear()
    {
        m_members.clear();
    }

    Party Clone() const;

    std::vector<std::shared_ptr<PlayerCharacter>> GetAliveMembers() const;
    std::shared_ptr<PlayerCharacter> FindMember(const std::string& name) const;
    void AddCharacter(std::shared_ptr<PlayerCharacter> character);
    void AddCharacter(const std::vector<std::shared_ptr<PlayerCharacter>>& characters);
    void RemoveCharacter(size_t index);
    void RemoveCharacter(const PlayerCharacter* character);
    bool RemoveCharacterByName(const std::string& name);
    int CalcAvgLevel() const;
    double CalculateAveragePower() const;
    bool IsDefeated() const;
    void MarkAllDefeated();
    void ReviveAll(int hp = 1);
    bool ReviveMember(const std::string& name, int hp = 1);

    std::string FormatParty() const;
    void PrintParty() const;
    bool SearchCharacter(const std::string& name) const;
    bool SearchCharacterByFullName(const std::string& name) const;
    std::string DistributeReward(const Reward& reward);
    void SortByLevel();
};
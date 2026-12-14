#pragma once
#include "playercharacter.hpp"
#include "reward.hpp"
#include <memory>
#include <string>
#include <vector>

class Party
{
private:
    std::string m_name = "Отряд искателей приключений";
    std::vector<std::shared_ptr<PlayerCharacter>> m_members;

public:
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

    std::vector<std::shared_ptr<PlayerCharacter>> GetAliveMembers() const;
    void AddCharacter(std::shared_ptr<PlayerCharacter> character);
    void AddCharacter(const std::vector<std::shared_ptr<PlayerCharacter>>& characters);
    void RemoveCharacter(size_t index);
    void RemoveCharacter(const PlayerCharacter* character);
    int CalcAvgLevel() const;
    void PrintParty() const;
    bool SearchCharacter(const std::string& name) const;
    bool SearchCharacterByFullName(const std::string& name) const;
    std::string DistributeReward(const Reward& reward);
    void SortByLevel();
};
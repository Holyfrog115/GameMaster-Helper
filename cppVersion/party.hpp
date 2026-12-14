#pragma once
#include "ilootable.hpp"
#include "playercharacter.hpp"
#include <memory>
#include <vector>

class Party
{
private:
    std::vector<std::shared_ptr<PlayerCharacter>> m_members;

public:
    Party();
    Party(std::shared_ptr<PlayerCharacter> character);
    Party(const std::vector<std::shared_ptr<PlayerCharacter>>& characters);
    ~Party() noexcept;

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
    void DistributeReward(const Ilootable& source) const;
    void DistributeReward(const std::vector<const Ilootable*>& sources) const;
    void SortByLevel();
};
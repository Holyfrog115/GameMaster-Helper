#pragma once
#include "common/exceptions.hpp"
#include "model/ability.hpp"
#include "model/attributes.hpp"
#include "model/condition.hpp"
#include "model/damagetype.hpp"
#include "policy/idamagepolicy.hpp"
#include <map>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

class BaseCreature
{
private:
    std::string m_name;
    int m_currentHp;
    int m_maxHp;
    int m_armorClass;
    inline static int s_creatureCount = 0;
    std::shared_ptr<IDamagePolicy> m_defaultDamagePolicy;
    std::map<DamageType, std::shared_ptr<IDamagePolicy>> m_damagePolicies;
    std::vector<Condition> m_conditions;
    std::vector<std::shared_ptr<Ability>> m_abilities;

protected:
    Attributes m_attributes;
    bool m_isDefeated = false;
    BaseCreature(const BaseCreature& other);
    BaseCreature(BaseCreature&& other) noexcept;
    BaseCreature& operator=(const BaseCreature& other);
    BaseCreature& operator=(BaseCreature&& other) noexcept = default;

public:
    BaseCreature(const std::string& name, int maxHp, int strength, int dexterity, int constitution, int intelligence,
                 int wisdom, int charisma, int armorClass = 10);
    BaseCreature();
    virtual ~BaseCreature() noexcept;

    virtual std::unique_ptr<BaseCreature> Clone() const = 0;
    virtual int GetProficiencyBonus() const             = 0;

    static int GetCreatureCount()
    {
        return s_creatureCount;
    }

    std::string GetName() const
    {
        return m_name;
    }
    bool IsDefeated() const
    {
        return m_isDefeated;
    }
    int GetCurrentHp() const
    {
        return m_currentHp;
    }
    int GetMaxHp() const
    {
        return m_maxHp;
    }
    int GetArmorClass() const
    {
        return m_armorClass;
    }
    int GetStrength() const
    {
        return m_attributes.GetStrength();
    }
    int GetDexterity() const
    {
        return m_attributes.GetDexterity();
    }
    int GetConstitution() const
    {
        return m_attributes.GetConstitution();
    }
    int GetIntelligence() const
    {
        return m_attributes.GetIntelligence();
    }
    int GetWisdom() const
    {
        return m_attributes.GetWisdom();
    }
    int GetCharisma() const
    {
        return m_attributes.GetCharisma();
    }
    const std::array<int, 6>& GetAttributeScores() const
    {
        return m_attributes.GetScores();
    }

    void SetName(std::string name)
    {
        m_name = std::move(name);
    }
    void SetCurrentHp(int hp)
    {
        if (hp < 0)
        {
            m_currentHp = 0;
        }
        else if (hp > m_maxHp)
        {
            m_currentHp = m_maxHp;
        }
        else
        {
            m_currentHp = hp;
        }
    }
    void SetMaxHp(int hp)
    {
        if (hp < 1)
        {
            throw InvalidStatException("Максимальное здоровье должно быть >= 1.");
        }
        m_maxHp = hp;
        if (m_currentHp > m_maxHp)
        {
            m_currentHp = m_maxHp;
        }
    }
    void SetStrength(int strength)
    {
        m_attributes.SetStrength(strength);
    }
    void SetDexterity(int dexterity)
    {
        m_attributes.SetDexterity(dexterity);
    }
    void SetConstitution(int constitution)
    {
        m_attributes.SetConstitution(constitution);
    }
    void SetIntelligence(int intelligence)
    {
        m_attributes.SetIntelligence(intelligence);
    }
    void SetWisdom(int wisdom)
    {
        m_attributes.SetWisdom(wisdom);
    }
    void SetCharisma(int charisma)
    {
        m_attributes.SetCharisma(charisma);
    }
    void SetArmorClass(int armorClass)
    {
        if (armorClass < 1)
        {
            throw InvalidStatException("Класс защиты должен быть >= 1.");
        }
        m_armorClass = armorClass;
    }

    virtual int TakeDamage(int damage, DamageType type = DamageType::Bludgeoning);
    virtual int Heal(int heal);
    int RollInitiative() const;
    int CalculateModifier(const std::string& attribute) const;
    virtual void PrintInfo() const;
    virtual void TakeTurn() = 0;
    void PrintCategory() const;

    void SetDamagePolicy(std::shared_ptr<IDamagePolicy> policy);
    void SetDamagePolicy(DamageType type, std::shared_ptr<IDamagePolicy> policy);
    std::string GetDamagePolicyName(DamageType type = DamageType::Bludgeoning) const;

    bool ApplyCondition(const Condition& condition);
    void RemoveExpiredConditions();
    void ClearConditions();
    bool CanAct() const;
    const std::vector<Condition>& GetConditions() const
    {
        return m_conditions;
    }

    void AddAbility(std::shared_ptr<Ability> ability);
    const std::vector<std::shared_ptr<Ability>>& GetAbilities() const
    {
        return m_abilities;
    }
    ActionResult UseAbility(std::size_t index, BaseCreature& target);

    virtual std::string Describe() const = 0;
};

std::ostream& operator<<(std::ostream& out, const BaseCreature& creature);
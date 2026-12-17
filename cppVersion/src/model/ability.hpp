#pragma once
#include "model/condition.hpp"
#include "model/damagetype.hpp"
#include <memory>
#include <optional>
#include <string>

class BaseCreature;

struct ActionResult
{
    bool success = false;
    std::string description;
};

class Ability
{
protected:
    std::string m_name;

private:
    bool m_requiresSlot;

public:
    Ability(std::string name, bool requiresSlot = false);
    virtual ~Ability() noexcept = default;

    const std::string& GetName() const
    {
        return m_name;
    }

    bool RequiresSlot() const
    {
        return m_requiresSlot;
    }

    virtual ActionResult Apply(BaseCreature& actor, BaseCreature& target) const = 0;
    virtual std::string Describe() const                                        = 0;
    virtual std::unique_ptr<Ability> Clone() const                              = 0;
};

class AttackAbility : public Ability
{
private:
    std::string m_damageDice;
    DamageType m_damageType;
    std::string m_attackStat;
    bool m_addStatToDamage;
    bool m_isSavingThrow;
    std::string m_saveStat;
    bool m_halfDamageOnSave;
    std::optional<Condition> m_onHitCondition;

public:
    AttackAbility(std::string name, std::string damageDice, DamageType damageType, std::string attackStat = "str",
                  bool addStatToDamage = true, std::optional<Condition> onHitCondition = std::nullopt,
                  bool requiresSlot = false);

    AttackAbility(std::string name, std::string damageDice, DamageType damageType, std::string casterStat,
                  std::string targetSaveStat, bool halfDamageOnSave = true,
                  std::optional<Condition> onHitCondition = std::nullopt, bool requiresSlot = true);

    int CalculateSaveDC(const BaseCreature& actor) const;
    ActionResult Apply(BaseCreature& actor, BaseCreature& target) const override;
    std::string Describe() const override;
    std::unique_ptr<Ability> Clone() const override;
};

class HealAbility : public Ability
{
private:
    std::string m_healDice;
    std::string m_casterStat;

public:
    HealAbility(std::string name, std::string healDice, std::string casterStat = "wis", bool requiresSlot = true);

    ActionResult Apply(BaseCreature& actor, BaseCreature& target) const override;
    std::string Describe() const override;
    std::unique_ptr<Ability> Clone() const override;
};
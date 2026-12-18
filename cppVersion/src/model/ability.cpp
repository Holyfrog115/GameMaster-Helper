#include "model/ability.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "model/basecreature.hpp"
#include <algorithm>
#include <sstream>
#include <utility>

Ability::Ability(std::string name, bool requiresSlot)
    : m_name{std::move(name)}
    , m_requiresSlot{requiresSlot}
{
    if (m_name.empty())
    {
        throw InvalidStatException("Название способности не может быть пустым.");
    }
}

AttackAbility::AttackAbility(std::string name, std::string damageDice, DamageType damageType, std::string attackStat,
                             bool addStatToDamage, std::optional<Condition> onHitCondition, bool requiresSlot)
    : Ability{std::move(name), requiresSlot}
    , m_damageDice{std::move(damageDice)}
    , m_damageType{damageType}
    , m_attackStat{std::move(attackStat)}
    , m_addStatToDamage{addStatToDamage}
    , m_isSavingThrow{false}
    , m_saveStat{}
    , m_halfDamageOnSave{false}
    , m_onHitCondition{std::move(onHitCondition)}
{
    if (m_damageDice.empty())
    {
        throw InvalidStatException("Формула урона способности не может быть пустой.");
    }
}

AttackAbility::AttackAbility(std::string name, std::string damageDice, DamageType damageType, std::string casterStat,
                             std::string targetSaveStat, bool halfDamageOnSave, std::optional<Condition> onHitCondition,
                             bool requiresSlot)
    : Ability{std::move(name), requiresSlot}
    , m_damageDice{std::move(damageDice)}
    , m_damageType{damageType}
    , m_attackStat{std::move(casterStat)}
    , m_addStatToDamage{false}
    , m_isSavingThrow{true}
    , m_saveStat{std::move(targetSaveStat)}
    , m_halfDamageOnSave{halfDamageOnSave}
    , m_onHitCondition{std::move(onHitCondition)}
{
    if (m_damageDice.empty())
    {
        throw InvalidStatException("Формула урона способности не может быть пустой.");
    }
}

int AttackAbility::CalculateSaveDC(const BaseCreature& actor) const
{
    return 8 + actor.CalculateModifier(m_attackStat) + actor.GetProficiencyBonus();
}

ActionResult AttackAbility::Apply(BaseCreature& actor, BaseCreature& target) const
{
    if (target.IsDefeated())
    {
        throw DeadCreatureException(target.GetName());
    }

    std::ostringstream oss;

    if (!m_isSavingThrow)
    {
        int d20         = RollD20();
        int attackBonus = actor.CalculateModifier(m_attackStat) + actor.GetProficiencyBonus();
        int totalAttack = d20 + attackBonus;
        bool isCrit     = (d20 == 20);
        bool isHit      = (d20 != 1) && (isCrit || totalAttack >= target.GetArmorClass());

        oss << actor.GetName() << " использует \"" << m_name << "\" против " << target.GetName()
            << " (бросок атаки: " << d20 << "+" << attackBonus << "=" << totalAttack << " против КЗ "
            << target.GetArmorClass() << "): ";

        if (!isHit)
        {
            oss << "промах.";
            return ActionResult{false, oss.str()};
        }

        int rawDamage = RollDiceFormula(m_damageDice);
        if (isCrit)
        {
            rawDamage += RollDiceFormula(m_damageDice);
        }
        if (m_addStatToDamage)
        {
            rawDamage += actor.CalculateModifier(m_attackStat);
        }
        rawDamage = std::max(0, rawDamage);

        int actualDamage = target.TakeDamage(rawDamage, m_damageType);
        oss << (isCrit ? "критический удар! " : "попадание! ") << "Нанесено " << actualDamage << " ед. урона ("
            << DamageTypeToString(m_damageType) << ", базовый: " << rawDamage << ").";

        if (m_onHitCondition.has_value() && !target.IsDefeated())
        {
            target.ApplyCondition(*m_onHitCondition);
            oss << " Накладывается состояние: " << m_onHitCondition->Describe() << ".";
        }

        return ActionResult{true, oss.str()};
    }

    int dc       = CalculateSaveDC(actor);
    int saveRoll = RollD20() + target.CalculateModifier(m_saveStat);
    bool saved   = (saveRoll >= dc);

    oss << actor.GetName() << " применяет \"" << m_name << "\" на " << target.GetName() << " (спасбросок " << m_saveStat
        << ": " << saveRoll << " vs СЛ " << dc << "): ";

    int rawDamage = std::max(0, RollDiceFormula(m_damageDice));
    if (saved)
    {
        if (!m_halfDamageOnSave)
        {
            oss << "успех, эффект полностью избегнут.";
            return ActionResult{false, oss.str()};
        }
        rawDamage /= 2;
        int actualDamage = target.TakeDamage(rawDamage, m_damageType);
        oss << "успех (половина урона), нанесено " << actualDamage << " ед. урона (" << DamageTypeToString(m_damageType)
            << ").";
        return ActionResult{true, oss.str()};
    }

    int actualDamage = target.TakeDamage(rawDamage, m_damageType);
    oss << "провал! Нанесено " << actualDamage << " ед. урона (" << DamageTypeToString(m_damageType) << ").";

    if (m_onHitCondition.has_value() && !target.IsDefeated())
    {
        target.ApplyCondition(*m_onHitCondition);
        oss << " Накладывается состояние: " << m_onHitCondition->Describe() << ".";
    }

    return ActionResult{true, oss.str()};
}

std::string AttackAbility::Describe() const
{
    std::ostringstream oss;
    oss << m_name << " [" << (m_isSavingThrow ? ("Спасбросок " + m_saveStat) : ("Атака (" + m_attackStat + ")"))
        << ", урон: " << m_damageDice << " (" << DamageTypeToString(m_damageType) << ")";
    if (m_onHitCondition.has_value())
    {
        oss << ", эффект: " << m_onHitCondition->GetName();
    }
    oss << "]";
    return oss.str();
}

std::unique_ptr<Ability> AttackAbility::Clone() const
{
    return std::make_unique<AttackAbility>(*this);
}

HealAbility::HealAbility(std::string name, std::string healDice, std::string casterStat, bool requiresSlot)
    : Ability{std::move(name), requiresSlot}
    , m_healDice{std::move(healDice)}
    , m_casterStat{std::move(casterStat)}
{
    if (m_healDice.empty())
    {
        throw InvalidStatException("Формула лечения не может быть пустой.");
    }
}

ActionResult HealAbility::Apply(BaseCreature& actor, BaseCreature& target) const
{
    if (target.IsDefeated())
    {
        throw DeadCreatureException(target.GetName());
    }

    int bonus      = m_casterStat.empty() ? 0 : actor.CalculateModifier(m_casterStat);
    int healAmount = std::max(1, RollDiceFormula(m_healDice) + bonus);
    int restored   = target.Heal(healAmount);

    std::ostringstream oss;
    oss << actor.GetName() << " использует \"" << m_name << "\" на " << target.GetName() << " и восстанавливает "
        << restored << " HP (текущее здоровье: " << target.GetCurrentHp() << "/" << target.GetMaxHp() << ").";

    return ActionResult{true, oss.str()};
}

std::string HealAbility::Describe() const
{
    return m_name + " [Лечение: " + m_healDice + (m_casterStat.empty() ? "" : (" + " + m_casterStat)) + "]";
}

std::unique_ptr<Ability> HealAbility::Clone() const
{
    return std::make_unique<HealAbility>(*this);
}
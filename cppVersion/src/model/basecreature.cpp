#include "model/basecreature.hpp"
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include "policy/normaldp.hpp"
#include <algorithm>
#include <iostream>

BaseCreature::BaseCreature(const std::string& name, int maxHp, int strength, int dexterity, int constitution,
                           int intelligence, int wisdom, int charisma, int armorClass)
    : m_name{name}
    , m_defaultDamagePolicy{std::make_shared<NormalDamagePolicy>()}
    , m_attributes{strength, dexterity, constitution, intelligence, wisdom, charisma}
{
    if (maxHp < 1)
    {
        throw InvalidStatException("Максимальное здоровье должно быть >= 1.");
    }
    if (armorClass < 1)
    {
        throw InvalidStatException("Класс защиты должен быть >= 1.");
    }
    m_maxHp      = maxHp;
    m_currentHp  = m_maxHp;
    m_armorClass = armorClass;
    ++s_creatureCount;
}

BaseCreature::BaseCreature()
    : BaseCreature{"", 1, 10, 10, 10, 10, 10, 10, 10}
{
}

BaseCreature::BaseCreature(const BaseCreature& other)
    : m_name{other.m_name}
    , m_currentHp{other.m_currentHp}
    , m_maxHp{other.m_maxHp}
    , m_armorClass{other.m_armorClass}
    , m_defaultDamagePolicy{other.m_defaultDamagePolicy ? other.m_defaultDamagePolicy
                                                        : std::make_shared<NormalDamagePolicy>()}
    , m_damagePolicies{other.m_damagePolicies}
    , m_conditions{other.m_conditions}
    , m_abilities{other.m_abilities}
    , m_attributes{other.m_attributes}
    , m_isDefeated{other.m_isDefeated}
{
    ++s_creatureCount;
}

BaseCreature::BaseCreature(BaseCreature&& other) noexcept
    : m_name{std::move(other.m_name)}
    , m_currentHp{other.m_currentHp}
    , m_maxHp{other.m_maxHp}
    , m_armorClass{other.m_armorClass}
    , m_defaultDamagePolicy{std::move(other.m_defaultDamagePolicy)}
    , m_damagePolicies{std::move(other.m_damagePolicies)}
    , m_conditions{std::move(other.m_conditions)}
    , m_abilities{std::move(other.m_abilities)}
    , m_attributes{std::move(other.m_attributes)}
    , m_isDefeated{other.m_isDefeated}
{
    ++s_creatureCount;
}

BaseCreature& BaseCreature::operator=(const BaseCreature& other)
{
    if (this == &other)
    {
        return *this;
    }

    m_name       = other.m_name;
    m_currentHp  = other.m_currentHp;
    m_maxHp      = other.m_maxHp;
    m_armorClass = other.m_armorClass;
    m_defaultDamagePolicy =
        other.m_defaultDamagePolicy ? other.m_defaultDamagePolicy : std::make_shared<NormalDamagePolicy>();
    m_damagePolicies = other.m_damagePolicies;
    m_conditions     = other.m_conditions;
    m_abilities      = other.m_abilities;
    m_attributes     = other.m_attributes;
    m_isDefeated     = other.m_isDefeated;

    return *this;
}

BaseCreature::~BaseCreature() noexcept
{
    --s_creatureCount;
}

int BaseCreature::TakeDamage(int damage, DamageType type)
{
    if (m_isDefeated)
    {
        throw DeadCreatureException(GetName());
    }
    if (damage < 0)
    {
        throw InvalidStatException("Значение урона не может быть отрицательным.");
    }

    auto policy = m_defaultDamagePolicy;
    auto it     = m_damagePolicies.find(type);
    if (it != m_damagePolicies.end() && it->second != nullptr)
    {
        policy = it->second;
    }

    int actualDamage = std::max(0, policy ? policy->ModifyDamage(damage) : damage);
    m_currentHp      = std::max(0, m_currentHp - actualDamage);
    return actualDamage;
}

void BaseCreature::SetDamagePolicy(std::shared_ptr<IDamagePolicy> policy)
{
    if (!policy)
    {
        throw InvalidStatException("Политика расчёта урона не может быть пустой.");
    }
    m_defaultDamagePolicy = std::move(policy);
}

void BaseCreature::SetDamagePolicy(DamageType type, std::shared_ptr<IDamagePolicy> policy)
{
    if (!policy)
    {
        throw InvalidStatException("Политика расчёта урона не может быть пустой.");
    }
    m_damagePolicies[type] = std::move(policy);
}

std::string BaseCreature::GetDamagePolicyName(DamageType type) const
{
    auto it = m_damagePolicies.find(type);
    if (it != m_damagePolicies.end() && it->second != nullptr)
    {
        return it->second->GetPolicyName();
    }
    return m_defaultDamagePolicy ? m_defaultDamagePolicy->GetPolicyName() : "Обычный урон (x1)";
}

int BaseCreature::Heal(int heal)
{
    if (IsDefeated())
    {
        throw DeadCreatureException(GetName());
    }
    if (heal < 0)
    {
        throw InvalidStatException("Значение исцеления не может быть отрицательным.");
    }

    int before  = m_currentHp;
    m_currentHp = std::min(m_maxHp, m_currentHp + heal);
    return m_currentHp - before;
}

bool BaseCreature::ApplyCondition(const Condition& condition)
{
    if (m_isDefeated)
    {
        return false;
    }

    auto it = std::ranges::find_if(m_conditions, [&condition](const Condition& existing)
                                   { return existing.GetName() == condition.GetName(); });
    if (it != m_conditions.end())
    {
        if (condition.GetRemainingRounds() > it->GetRemainingRounds())
        {
            *it = condition;
        }
        return true;
    }

    m_conditions.push_back(condition);
    return true;
}

void BaseCreature::RemoveExpiredConditions()
{
    for (Condition& condition : m_conditions)
    {
        condition.DecreaseDuration();
    }
    std::erase_if(m_conditions, [](const Condition& condition) { return condition.IsExpired(); });
}

void BaseCreature::ClearConditions()
{
    m_conditions.clear();
}

bool BaseCreature::CanAct() const
{
    if (m_isDefeated || m_currentHp <= 0)
    {
        return false;
    }

    return std::ranges::none_of(m_conditions, [](const Condition& c) { return c.BlocksActions(); });
}

void BaseCreature::AddAbility(std::shared_ptr<Ability> ability)
{
    if (!ability)
    {
        throw InvalidStatException("Способность не может быть пустой.");
    }
    m_abilities.push_back(std::move(ability));
}

ActionResult BaseCreature::UseAbility(std::size_t index, BaseCreature& target)
{
    if (!CanAct())
    {
        throw GameRuleException("Существо \"" + m_name + "\" не может совершать действия в текущем состоянии.");
    }
    if (index >= m_abilities.size())
    {
        throw GameRuleException("Некорректный номер способности для \"" + m_name + "\".");
    }

    return m_abilities[index]->Apply(*this, target);
}

int BaseCreature::RollInitiative() const
{
    return RollD20() + CalculateModifier("dex");
}

int BaseCreature::CalculateModifier(const std::string& attribute) const
{
    return m_attributes.CalculateModifier(attribute);
}

void BaseCreature::PrintInfo() const
{
    std::string name = GetName();
    if (name.length() > 64)
    {
        name = name.substr(0, 64) + "...";
    }
    std::cout << " - Имя персонажа: " << name << "\n";
    std::cout << " - Класс защиты (КЗ): " << GetArmorClass() << "\n";
    std::cout << " - Максимальное здоровье: " << GetMaxHp() << "\n";
    std::cout << " - Текущее здоровье: " << GetCurrentHp() << "\n";
}

void BaseCreature::PrintCategory() const
{
    std::cout << "Категория: Базовое существо\n";
}

std::ostream& operator<<(std::ostream& out, const BaseCreature& creature)
{
    return out << creature.Describe();
}
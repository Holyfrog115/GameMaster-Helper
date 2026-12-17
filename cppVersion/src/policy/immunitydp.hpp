#pragma once
#include "policy/idamagepolicy.hpp"
#include <memory>
#include <string>

class ImmunityDamagePolicy : public IDamagePolicy
{
public:
    int ModifyDamage(int /*rawDamage*/) const override
    {
        return 0;
    }

    std::string GetPolicyName() const override
    {
        return "Иммунитет (x0)";
    }

    std::unique_ptr<IDamagePolicy> Clone() const override
    {
        return std::make_unique<ImmunityDamagePolicy>(*this);
    }
};
package com.github.holyfrog115.gmhelper.model;

public class ImmunityDamagePolicy implements DamagePolicy {
    @Override
    public int modifyDamage(int rawDamage) {
        return 0;
    }

    @Override
    public String getPolicyName() {
        return "Иммунитет (x0)";
    }
}
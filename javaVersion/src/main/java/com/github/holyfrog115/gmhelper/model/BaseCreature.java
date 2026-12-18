package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.util.ArrayList;
import java.util.Collections;
import java.util.EnumMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

public abstract class BaseCreature implements Comparable<BaseCreature> {
    private String name;
    private int currentHp;
    private int maxHp;
    private int armorClass;
    private DamagePolicy defaultDamagePolicy;
    private final Map<DamageType, DamagePolicy> damagePolicies;
    private final List<Condition> conditions;
    private final List<Ability> abilities;

    protected Attributes attributes;
    protected boolean isDefeated = false;

    public BaseCreature(String name, int maxHp, int strength, int dexterity, int constitution,
                        int intelligence, int wisdom, int charisma, int armorClass) {
        if (maxHp < 1) {
            throw new InvalidStatException("Максимальное здоровье должно быть >= 1.");
        }
        if (armorClass < 1) {
            throw new InvalidStatException("Класс защиты должен быть >= 1.");
        }
        this.name = name;
        this.maxHp = maxHp;
        this.currentHp = maxHp;
        this.armorClass = armorClass;
        this.defaultDamagePolicy = new NormalDamagePolicy();
        this.damagePolicies = new EnumMap<>(DamageType.class);
        this.conditions = new ArrayList<>();
        this.abilities = new ArrayList<>();
        this.attributes = new Attributes(strength, dexterity, constitution, intelligence, wisdom, charisma);
    }

    public BaseCreature(String name, int maxHp, int strength, int dexterity, int constitution,
                        int intelligence, int wisdom, int charisma) {
        this(name, maxHp, strength, dexterity, constitution, intelligence, wisdom, charisma, 10);
    }

    public BaseCreature() {
        this("", 1, 10, 10, 10, 10, 10, 10, 10);
    }

    protected BaseCreature(BaseCreature other) {
        this.name = other.name;
        this.currentHp = other.currentHp;
        this.maxHp = other.maxHp;
        this.armorClass = other.armorClass;
        this.defaultDamagePolicy = (other.defaultDamagePolicy != null)
                ? other.defaultDamagePolicy
                : new NormalDamagePolicy();
        this.damagePolicies = new EnumMap<>(other.damagePolicies);
        this.conditions = new ArrayList<>(other.conditions.size());
        for (Condition c : other.conditions) {
            this.conditions.add(new Condition(c));
        }
        this.abilities = new ArrayList<>(other.abilities);
        this.attributes = new Attributes(other.attributes);
        this.isDefeated = other.isDefeated;
    }

    @Override
    public abstract BaseCreature clone();

    public abstract int getProficiencyBonus();

    public abstract void takeTurn();

    public abstract String describe();

    public String getName() {
        return name;
    }

    public boolean isDefeated() {
        return isDefeated;
    }

    public int getCurrentHp() {
        return currentHp;
    }

    public int getMaxHp() {
        return maxHp;
    }

    public int getArmorClass() {
        return armorClass;
    }

    public int getStrength() {
        return attributes.getStrength();
    }

    public int getDexterity() {
        return attributes.getDexterity();
    }

    public int getConstitution() {
        return attributes.getConstitution();
    }

    public int getIntelligence() {
        return attributes.getIntelligence();
    }

    public int getWisdom() {
        return attributes.getWisdom();
    }

    public int getCharisma() {
        return attributes.getCharisma();
    }

    public int[] getAttributeScores() {
        return attributes.getScores();
    }

    public void setName(String name) {
        this.name = name;
    }

    public void setCurrentHp(int hp) {
        if (hp < 0) {
            this.currentHp = 0;
        } else if (hp > this.maxHp) {
            this.currentHp = this.maxHp;
        } else {
            this.currentHp = hp;
        }
    }

    public void setMaxHp(int hp) {
        if (hp < 1) {
            throw new InvalidStatException("Максимальное здоровье должно быть >= 1.");
        }
        this.maxHp = hp;
        if (this.currentHp > this.maxHp) {
            this.currentHp = this.maxHp;
        }
    }

    public void setArmorClass(int armorClass) {
        if (armorClass < 1) {
            throw new InvalidStatException("Класс защиты должен быть >= 1.");
        }
        this.armorClass = armorClass;
    }

    public void setStrength(int strength) {
        attributes.setStrength(strength);
    }

    public void setDexterity(int dexterity) {
        attributes.setDexterity(dexterity);
    }

    public void setConstitution(int constitution) {
        attributes.setConstitution(constitution);
    }

    public void setIntelligence(int intelligence) {
        attributes.setIntelligence(intelligence);
    }

    public void setWisdom(int wisdom) {
        attributes.setWisdom(wisdom);
    }

    public void setCharisma(int charisma) {
        attributes.setCharisma(charisma);
    }

    public int takeDamage(int damage, DamageType type) {
        if (isDefeated) {
            throw new DeadCreatureException(getName());
        }
        if (damage < 0) {
            throw new InvalidStatException("Значение урона не может быть отрицательным.");
        }

        DamagePolicy policy = damagePolicies.getOrDefault(type, defaultDamagePolicy);
        int actualDamage = Math.max(0, (policy != null) ? policy.modifyDamage(damage) : damage);
        currentHp = Math.max(0, currentHp - actualDamage);
        return actualDamage;
    }

    public int takeDamage(int damage) {
        return takeDamage(damage, DamageType.BLUDGEONING);
    }

    public int heal(int heal) {
        if (isDefeated) {
            throw new DeadCreatureException(getName());
        }
        if (heal < 0) {
            throw new InvalidStatException("Значение исцеления не может быть отрицательным.");
        }

        int before = currentHp;
        currentHp = Math.min(maxHp, currentHp + heal);
        return currentHp - before;
    }

    public int rollInitiative() {
        return DiceUtils.rollD20() + calculateModifier("dex");
    }

    public int calculateModifier(String attribute) {
        return attributes.calculateModifier(attribute);
    }

    public void setDamagePolicy(DamagePolicy policy) {
        if (policy == null) {
            throw new InvalidStatException("Политика расчёта урона не может быть пустой.");
        }
        this.defaultDamagePolicy = policy;
    }

    public void setDamagePolicy(DamageType type, DamagePolicy policy) {
        if (type == null || policy == null) {
            throw new InvalidStatException("Тип урона и политика расчёта урона не могут быть пустыми.");
        }
        this.damagePolicies.put(type, policy);
    }

    public String getDamagePolicyName(DamageType type) {
        DamagePolicy policy = damagePolicies.getOrDefault(type, defaultDamagePolicy);
        return (policy != null) ? policy.getPolicyName() : "Обычный урон (x1)";
    }

    public boolean applyCondition(Condition condition) {
        if (isDefeated || condition == null) {
            return false;
        }

        for (int i = 0; i < conditions.size(); i++) {
            Condition existing = conditions.get(i);
            if (existing.getName().equals(condition.getName())) {
                if (condition.getRemainingRounds() > existing.getRemainingRounds()) {
                    conditions.set(i, new Condition(condition));
                }
                return true;
            }
        }

        conditions.add(new Condition(condition));
        return true;
    }

    public void removeExpiredConditions() {
        for (Condition condition : conditions) {
            condition.decreaseDuration();
        }
        conditions.removeIf(Condition::isExpired);
    }

    public void clearConditions() {
        conditions.clear();
    }

    public boolean canAct() {
        if (isDefeated || currentHp <= 0) {
            return false;
        }
        return conditions.stream().noneMatch(Condition::blocksActions);
    }

    public List<Condition> getConditions() {
        return Collections.unmodifiableList(conditions);
    }

    public void addAbility(Ability ability) {
        if (ability == null) {
            throw new InvalidStatException("Способность не может быть пустой.");
        }
        abilities.add(ability);
    }

    public List<Ability> getAbilities() {
        return Collections.unmodifiableList(abilities);
    }

    public ActionResult useAbility(int index, BaseCreature target) {
        if (!canAct()) {
            throw new GameRuleException("Существо \"" + name + "\" не может совершать действия в текущем состоянии.");
        }
        if (index < 0 || index >= abilities.size()) {
            throw new GameRuleException("Некорректный номер способности для \"" + name + "\".");
        }
        return abilities.get(index).apply(this, target);
    }

    @Override
    public String toString() {
        return describe();
    }

    @Override
    public int compareTo(BaseCreature other) {
        return this.name.compareTo(other.name);
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj == null || getClass() != obj.getClass()) {
            return false;
        }
        BaseCreature other = (BaseCreature) obj;
        return currentHp == other.currentHp
                && maxHp == other.maxHp
                && armorClass == other.armorClass
                && isDefeated == other.isDefeated
                && Objects.equals(name, other.name)
                && Objects.equals(attributes, other.attributes);
    }

    @Override
    public int hashCode() {
        return Objects.hash(name, currentHp, maxHp, armorClass, isDefeated, attributes);
    }
}
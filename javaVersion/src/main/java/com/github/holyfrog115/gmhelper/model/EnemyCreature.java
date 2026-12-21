package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Objects;

public class EnemyCreature extends BaseCreature {
    private double challengeRating;
    private int xpReward;
    private String type;

    public EnemyCreature(int str, int dex, int con, int intelligence, int wis, int cha, String name,
                         int maxHp, double challengeRating, int xpReward, String type, int armorClass) {
        super(name, maxHp, str, dex, con, intelligence, wis, cha, armorClass);
        if (challengeRating < 0) {
            throw new InvalidStatException("Уровень опасности существа не может быть < 0.");
        }
        if (xpReward < 0) {
            throw new InvalidStatException("Количество опыта за победу над существом не может быть < 0.");
        }
        this.challengeRating = challengeRating;
        this.xpReward = xpReward;
        this.type = type;
    }

    public EnemyCreature(int str, int dex, int con, int intelligence, int wis, int cha, String name,
                         int maxHp, double challengeRating, int xpReward, String type) {
        this(str, dex, con, intelligence, wis, cha, name, maxHp, challengeRating, xpReward, type, 10);
    }

    public EnemyCreature() {
        this(10, 10, 10, 10, 10, 10, "", 1, 0, 0, "", 10);
    }

    public EnemyCreature(EnemyCreature other) {
        super(other);
        this.challengeRating = other.challengeRating;
        this.xpReward = other.xpReward;
        this.type = other.type;
    }

    @Override
    public EnemyCreature clone() {
        return new EnemyCreature(this);
    }

    @Override
    public int getProficiencyBonus() {
        return (challengeRating < 5.0) ? 2 : 2 + (int) (challengeRating - 1.0) / 4;
    }

    public double getChallengeRating() {
        return challengeRating;
    }

    public int getXpReward() {
        return xpReward;
    }

    public String getType() {
        return type;
    }

    public void setChallengeRating(double challengeRating) {
        if (challengeRating < 0) {
            throw new InvalidStatException("Уровень опасности существа не может быть < 0.");
        }
        this.challengeRating = challengeRating;
    }

    public void setXpReward(int xpReward) {
        if (xpReward < 0) {
            throw new InvalidStatException("Количество опыта за победу над существом не может быть < 0.");
        }
        this.xpReward = xpReward;
    }

    public void setType(String type) {
        this.type = type;
    }

    @Override
    public void takeTurn() {
        if (getCurrentHp() == 0) {
            isDefeated = true;
        }
    }

    @Override
    public int takeDamage(int damage, DamageType type) {
        if (isDefeated()) {
            throw new DeadCreatureException(getName());
        }
        int actual = super.takeDamage(damage, type);
        if (getCurrentHp() == 0) {
            isDefeated = true;
        }
        return actual;
    }

    @Override
    public String describe() {
        return "Вражеское существо: " + getName() + " (" + type + ", CR: " + challengeRating
                + ", КЗ: " + getArmorClass() + ", XP: " + xpReward
                + ", HP: " + getCurrentHp() + "/" + getMaxHp()
                + (isDefeated() ? ", Мертв" : "") + ")";
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (!super.equals(obj)) {
            return false;
        }
        EnemyCreature other = (EnemyCreature) obj;
        return Double.compare(challengeRating, other.challengeRating) == 0
                && xpReward == other.xpReward
                && Objects.equals(type, other.type);
    }

    @Override
    public int hashCode() {
        return Objects.hash(super.hashCode(), challengeRating, xpReward, type);
    }
}
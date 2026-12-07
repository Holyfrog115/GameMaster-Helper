package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Objects;

public class EnemyCreature extends BaseCreature implements Lootable {
    private double challengeRating;
    private int xpReward;
    private String type;

    public EnemyCreature(int str, int dex, int con, int intelligence, int wis, int cha, String name,
                         int maxHp, double challengeRating, int xpReward, String type) {
        super(name, maxHp, str, dex, con, intelligence, wis, cha);
        this.type = type;

        if (challengeRating < 0) {
            throw new InvalidStatException("Уровень опасности существа не может быть < 0.");
        }
        this.challengeRating = challengeRating;

        if (xpReward < 0) {
            throw new InvalidStatException("Количество опыта за победу над существом не может быть < 0.");
        }
        this.xpReward = xpReward;

        System.out.println("EnemyCreature() -> Объект создан");
    }

    public EnemyCreature() {
        this(10, 10, 10, 10, 10, 10, "", 1, 0, 0, "");
    }

    public EnemyCreature(EnemyCreature other) {
        super(other); // Поверхностное копирование ссылки attributes в BaseCreature
        this.challengeRating = other.challengeRating;
        this.xpReward = other.xpReward;
        this.type = other.type;
    }

    @Override
    public EnemyCreature clone() {
        return new EnemyCreature(this);
    }

    public double getChallengeRating() {
        return challengeRating;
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
    public String toString() {
        String displayName = getName();
        if (displayName.length() > 64) {
            displayName = displayName.substring(0, 64) + "...";
        }
        return """
             - Существо: %s
             - Максимальное здоровье: %d
             - Текущее здоровье: %d
             - Тип существа: %s
             - Уровень опасности: %s
             - Награда за победу: %d опыта
             - Характеристики:
            %s""".formatted(
                displayName,
                getMaxHp(),
                getCurrentHp(),
                type,
                challengeRating,
                xpReward,
                attributes
        );
    }

    @Override
    public void takeTurn() {
        if (getCurrentHp() == 0) {
            isDefeated = true;
            System.out.println(getName() + " погиб.");
            // Награда за победу над врагом добавляется в результаты битвы в трекере ходов
            // После чего существо удаляется из трекера
        } else {
            // Совершает ход
            System.out.println(getName() + " совершает атаку.");
        }
    }

    @Override
    public int getXpReward() {
        return xpReward;
    }

    @Override
    public int getGoldReward() {
        return (int) (challengeRating * 20);
    }

    @Override
    public String getLootDescription() {
        return """
                 Награды за победу над %s:
                 - %d золота
                 - %d опыта
                """.formatted(getName(), getGoldReward(), getXpReward());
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

    @Override
    public void takeDamage(int damage) {
        if (isDefeated) {
            throw new DeadCreatureException(getName());
        }
        super.takeDamage(damage);
        if (getCurrentHp() == 0) {
            isDefeated = true;
            System.out.println(getName() + " погиб.");
        }
    }
}
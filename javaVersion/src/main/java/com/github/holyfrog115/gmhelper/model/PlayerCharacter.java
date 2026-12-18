package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.util.Objects;

public final class PlayerCharacter extends BaseCreature {
    private int level;
    private int successfulSavingThrows = 0;
    private int failedSavingThrows = 0;
    private int xp = 0;
    private String characterClass;
    private Coins wallet = Coins.ZERO;

    public PlayerCharacter(int str, int dex, int con, int intel, int wis, int cha,
                           String name, int level, int maxHp, String characterClass, int armorClass) {
        super(name, maxHp, str, dex, con, intel, wis, cha, armorClass);
        if (level < 1 || level > 20) {
            throw new InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
        }
        this.level = level;
        this.characterClass = characterClass;
    }

    public PlayerCharacter(int str, int dex, int con, int intel, int wis, int cha,
                           String name, int level, int maxHp, String characterClass) {
        this(str, dex, con, intel, wis, cha, name, level, maxHp, characterClass, 10);
    }

    public PlayerCharacter() {
        this(10, 10, 10, 10, 10, 10, "", 1, 1, "", 10);
    }

    public PlayerCharacter(PlayerCharacter other) {
        super(other);
        this.level = other.level;
        this.successfulSavingThrows = other.successfulSavingThrows;
        this.failedSavingThrows = other.failedSavingThrows;
        this.xp = other.xp;
        this.characterClass = other.characterClass;
        this.wallet = other.wallet;
    }

    @Override
    public PlayerCharacter clone() {
        return new PlayerCharacter(this);
    }

    @Override
    public int getProficiencyBonus() {
        return 2 + (level - 1) / 4;
    }

    public int getLevel() {
        return level;
    }

    public String getCharacterClass() {
        return characterClass;
    }

    public Coins getWallet() {
        return wallet;
    }

    public int getXp() {
        return xp;
    }

    public int getSuccessfulSavingThrows() {
        return successfulSavingThrows;
    }

    public int getFailedSavingThrows() {
        return failedSavingThrows;
    }

    public int getXpToNextLevel() {
        if (level >= 20) {
            return 0;
        }
        return (level * 300) - xp;
    }

    public void setLevel(int level) {
        if (level < 1 || level > 20) {
            throw new InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
        }
        this.level = level;
    }

    public void setCharacterClass(String characterClass) {
        this.characterClass = characterClass;
    }

    public void levelUp() {
        if (level >= 20) {
            throw new GameRuleException("Достигнут максимальный уровень персонажа (20).");
        }
        level++;
    }

    public void leaveParty(Party party) {
        party.removeCharacter(this);
    }

    public String rollDeathSavingThrow() {
        if (isDefeated()) {
            throw new DeadCreatureException(getName());
        }
        if (getCurrentHp() > 0) {
            throw new GameRuleException(
                    "Спасбросок от смерти не требуется: у персонажа \"" + getName() + "\" > 0 HP.");
        }

        int roll = DiceUtils.rollD20();
        if (roll >= 10) {
            successfulSavingThrows++;
            if (successfulSavingThrows >= 3) {
                heal(1);
                return getName() + ": спасбросок " + roll
                        + " (успех 3/3) — персонаж приходит в сознание с 1 HP.";
            }
            return getName() + ": спасбросок " + roll + " (успех " + successfulSavingThrows + "/3).";
        }

        failedSavingThrows++;
        if (failedSavingThrows >= 3) {
            isDefeated = true;
            return getName() + ": спасбросок " + roll + " (провал 3/3) — персонаж погиб.";
        }
        return getName() + ": спасбросок " + roll + " (провал " + failedSavingThrows + "/3).";
    }

    @Override
    public void takeTurn() {
        if (isDefeated()) {
            return;
        }
        if (getCurrentHp() == 0) {
            rollDeathSavingThrow();
            return;
        }
        successfulSavingThrows = 0;
        failedSavingThrows = 0;
    }

    @Override
    public int takeDamage(int damage, DamageType type) {
        if (isDefeated()) {
            throw new DeadCreatureException(getName());
        }
        if (damage < 0) {
            throw new InvalidStatException("Значение урона не может быть отрицательным.");
        }

        if (getCurrentHp() == 0) {
            if (damage > 0) {
                failedSavingThrows++;
                if (failedSavingThrows >= 3) {
                    isDefeated = true;
                }
            }
            return 0;
        }

        return super.takeDamage(damage, type);
    }

    @Override
    public int heal(int heal) {
        int restored = super.heal(heal);
        if (getCurrentHp() > 0) {
            successfulSavingThrows = 0;
            failedSavingThrows = 0;
        }
        return restored;
    }

    public void revive(int hp) {
        if (hp < 1) {
            throw new InvalidStatException("Количество здоровья при воскрешении должно быть >= 1.");
        }
        isDefeated = false;
        successfulSavingThrows = 0;
        failedSavingThrows = 0;
        clearConditions();
        setCurrentHp(hp);
    }

    public boolean isUnconscious() {
        return !isDefeated() && getCurrentHp() == 0;
    }

    public void revive() {
        revive(1);
    }

    public void forceDefeat() {
        setCurrentHp(0);
        isDefeated = true;
    }

    public void addCoins(Coins amount) {
        if (amount == null || amount.compareTo(Coins.ZERO) < 0) {
            throw new InvalidStatException("Сумма пополнения не может быть отрицательной.");
        }
        wallet = wallet.plus(amount);
    }

    public void spendCoins(Coins amount) {
        if (amount == null || amount.compareTo(Coins.ZERO) < 0) {
            throw new InvalidStatException("Сумма списания не может быть отрицательной.");
        }
        if (wallet.compareTo(amount) < 0) {
            throw new GameRuleException("Недостаточно монет в кошельке персонажа \"" + getName() + "\".");
        }
        wallet = wallet.minus(amount);
    }

    public void addXp(int amount) {
        if (amount < 0) {
            throw new InvalidStatException("Количество опыта не может быть отрицательным.");
        }

        xp += amount;
        while (level < 20 && xp >= level * 300) {
            xp -= level * 300;
            levelUp();
        }
    }

    @Override
    public String describe() {
        String status = "";
        if (isDefeated()) {
            status = ", Мертв";
        } else if (getCurrentHp() == 0) {
            status = ", Без сознания";
        }

        return "Персонаж игрока: " + getName() + " (" + characterClass + ", ур. " + level
                + ", КЗ: " + getArmorClass() + ", HP: " + getCurrentHp() + "/" + getMaxHp() + status + ")";
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (!super.equals(obj)) {
            return false;
        }
        PlayerCharacter other = (PlayerCharacter) obj;
        return level == other.level
                && xp == other.xp
                && Objects.equals(characterClass, other.characterClass)
                && Objects.equals(wallet, other.wallet);
    }

    @Override
    public int hashCode() {
        return Objects.hash(super.hashCode(), level, xp, characterClass, wallet);
    }
}
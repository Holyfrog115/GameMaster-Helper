package com.github.holyfrog115.gmhelper.model;
import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;
import java.util.Objects;

public final class PlayerCharacter extends BaseCreature implements AutoCloseable {
    private int level;
    private int successfulSavingThrows = 0;
    private int failedSavingThrows = 0;
    private String characterClass;
    private int xp = 0;
    private Coins wallet = new Coins();

    public PlayerCharacter(int str, int dex, int con, int intel, int wis, int cha,
                           String name, int level, int maxHp, String characterClass) {
        super(name, maxHp, str, dex, con, intel, wis, cha);
        this.characterClass = characterClass;

        if (level < 1 || level > 20) {
            throw new InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
        }
        this.level = level;

        System.out.println("PlayerCharacter() -> Объект создан (" + getName() + ")");
    }

    public PlayerCharacter() {
        this(10, 10, 10, 10, 10, 10, "", 1, 1, "");
    }

    public PlayerCharacter(PlayerCharacter other) {
        super(other);
        this.attributes = new Attributes(other.attributes);
        this.characterClass = other.characterClass;
        this.successfulSavingThrows = other.successfulSavingThrows;
        this.failedSavingThrows = other.failedSavingThrows;
        this.level = other.level;
        this.xp = other.xp;
        this.wallet = other.wallet;
        System.out.println("PlayerCharacter(const PlayerCharacter& other) -> объект скопирован");
    }

    @Override
    public PlayerCharacter clone() {
        return new PlayerCharacter(this);
    }

    @Override
    public void close() {
        System.out.println("~PlayerCharacter() -> Объект уничтожен (" + getName() + ")");
    }

    // Get методы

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

    public int getXpToNextLevel() {
        if (level >= 20) {
            return 0;
        }
        return (level * 300) - xp;
    }

    // Set методы

    public void setLevel(int level) {
        if (level < 1 || level > 20) {
            throw new InvalidStatException("Уровень персонажа должен быть от 1 до 20.");
        }
        this.level = level;
    }

    public void setCharacterClass(String characterClass) {
        this.characterClass = characterClass;
    }

    // Основные методы

    public void levelUp() {
        if (level < 20) {
            level++;
            System.out.println("Уровень повышен. Текущий уровень: " + level);
        } else {
            throw new GameRuleException("Достигнут максимальный уровень персонажа (20).");
        }
    }

    public int calculateCarryingCapacity() {
        return attributes.calculateCarryingCapacity();
    }

    public void leaveParty(Party party) {
        party.removeCharacter(this);
    }

    @Override
    public void takeTurn() {
        if (isDefeated) {
            return;
        }
        if (getCurrentHp() == 0) {
            if (DiceUtils.rollD20() >= 10) {
                successfulSavingThrows++;
                System.out.println("Успешный спасбросок. (" + successfulSavingThrows + " из 3)");
            } else {
                failedSavingThrows++;
                System.out.println("Провальный спасбросок. (" + failedSavingThrows + " из 3)");
            }

            if (successfulSavingThrows == 3) {
                System.out.println(getName() + " стабилизировался и восстанавливает 1 HP");
                setCurrentHp(1);
            } else if (failedSavingThrows == 3) {
                isDefeated = true;
                System.out.println(getName() + " погиб.");
            }
        } else {
            successfulSavingThrows = 0;
            failedSavingThrows = 0;
            System.out.println("Персонаж игрока " + getName() + " совершает атаку.");
        }
    }

    @Override
    public String toString() {
        return """
                %s
                 - Класс: %s
                 - Уровень: %d
                 - Характеристики:
                %s""".formatted(super.toString(), characterClass, level, attributes);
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

    public static void printCategory() {
        System.out.println("Категория: Персонаж игрока");
    }

    @Override
    public void takeDamage(int damage) {
        if (isDefeated) {
            throw new DeadCreatureException(getName());
        }
        if (getCurrentHp() == 0) {
            if (damage < 0) {
                throw new InvalidStatException("Значение урона не может быть отрицательным.");
            }
            failedSavingThrows++;
            System.out.println(getName() + " получает урон и увеличивает количество провальных спасбросков ("
                    + failedSavingThrows + "/3)");
            if (failedSavingThrows == 3) {
                isDefeated = true;
                System.out.println(getName() + " погиб.");
            }
        } else {
            super.takeDamage(damage);
        }
    }

    public void addCoins(Coins amount) {
        if (amount == null || amount.compareTo(new Coins()) < 0) {
            throw new InvalidStatException("Сумма пополнения не может быть отрицательной.");
        }
        wallet = wallet.plus(amount);
    }

    public void spendCoins(Coins amount) {
        if (amount == null || amount.compareTo(new Coins()) < 0) {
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
}
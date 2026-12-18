package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

public class Reward {
    public enum RewardType {
        COINS,
        EXPERIENCE,
        ITEM,
        MIXED
    }

    private final RewardType type;
    private final Coins coins;
    private final int xp;
    private final String itemName;
    private final String itemRarity;

    public Reward(Coins coins) {
        if (coins == null || coins.compareTo(Coins.ZERO) < 0) {
            throw new InvalidStatException("Количество монет в награде не может быть отрицательным.");
        }
        this.type = RewardType.COINS;
        this.coins = coins;
        this.xp = 0;
        this.itemName = "";
        this.itemRarity = "";
    }

    public Reward(int xp) {
        if (xp < 0) {
            throw new InvalidStatException("Количество опыта в награде не может быть отрицательным.");
        }
        this.type = RewardType.EXPERIENCE;
        this.coins = Coins.ZERO;
        this.xp = xp;
        this.itemName = "";
        this.itemRarity = "";
    }

    public Reward(String itemName, String itemRarity) {
        if (itemName == null || itemName.isEmpty()) {
            throw new InvalidStatException("Название предмета в награде не может быть пустым.");
        }
        this.type = RewardType.ITEM;
        this.coins = Coins.ZERO;
        this.xp = 0;
        this.itemName = itemName;
        this.itemRarity = (itemRarity != null) ? itemRarity : "";
    }

    public Reward(Coins coins, int xp) {
        this(coins, xp, "", "");
    }

    public Reward(Coins coins, int xp, String itemName, String itemRarity) {
        if (coins == null || coins.compareTo(Coins.ZERO) < 0) {
            throw new InvalidStatException("Количество монет в награде не может быть отрицательным.");
        }
        if (xp < 0) {
            throw new InvalidStatException("Количество опыта в награде не может быть отрицательным.");
        }
        this.type = RewardType.MIXED;
        this.coins = coins;
        this.xp = xp;
        this.itemName = (itemName != null) ? itemName : "";
        this.itemRarity = (itemRarity != null) ? itemRarity : "";
    }

    public RewardType getType() {
        return type;
    }

    public Coins getCoins() {
        return coins;
    }

    public int getXp() {
        return xp;
    }

    public String getItemName() {
        return itemName;
    }

    public String getItemRarity() {
        return itemRarity;
    }

    public boolean hasItem() {
        return !itemName.isEmpty();
    }

    public String describe() {
        StringBuilder sb = new StringBuilder("Награда:");
        boolean empty = true;

        if (xp > 0) {
            sb.append("\n - Опыт: +").append(xp).append(" XP");
            empty = false;
        }
        if (coins.compareTo(Coins.ZERO) > 0) {
            sb.append("\n - Монеты: ").append(coins);
            empty = false;
        }
        if (hasItem()) {
            sb.append("\n - Предмет: \"").append(itemName).append("\"");
            if (!itemRarity.isEmpty()) {
                sb.append(" [").append(itemRarity).append("]");
            }
            empty = false;
        }
        if (empty) {
            sb.append(" отсутствует");
        }

        return sb.toString();
    }

    @Override
    public String toString() {
        return describe();
    }
}
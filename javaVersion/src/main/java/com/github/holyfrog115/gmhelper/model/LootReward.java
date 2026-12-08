package com.github.holyfrog115.gmhelper.model;

public sealed interface LootReward permits LootReward.CoinsReward, LootReward.XpReward, LootReward.ItemReward {
    record CoinsReward(Coins amount) implements LootReward {}
    record XpReward(int experience) implements LootReward {}
    record ItemReward(String name, String rarity) implements LootReward {}

    static void applyLoot(PlayerCharacter hero, LootReward reward) {
        if (hero == null || reward == null) {
            return;
        }
        switch (reward) {
            case CoinsReward coins -> {
                hero.addCoins(coins.amount());
                System.out.println(hero.getName() + " получает " + coins.amount()
                        + " монет (в кошельке: " + hero.getWallet() + ")");
            }
            case XpReward xp -> {
                hero.addXp(xp.experience());
                System.out.print(hero.getName() + " получает +" + xp.experience()
                        + " XP (ур. " + hero.getLevel());
                if (hero.getLevel() < 20) {
                    System.out.println(", до следующего уровня: " + hero.getXpToNextLevel() + " XP)");
                }
            }
            case ItemReward item -> System.out.println(hero.getName() + " забирает \""
                    + item.name() + "\" [" + item.rarity() + "]");
        }
    }

}

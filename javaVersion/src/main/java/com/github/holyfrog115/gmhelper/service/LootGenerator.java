package com.github.holyfrog115.gmhelper.service;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.Coins;
import com.github.holyfrog115.gmhelper.model.EnemyCreature;
import com.github.holyfrog115.gmhelper.model.Reward;
import com.github.holyfrog115.gmhelper.utils.DiceUtils;

import java.util.ArrayList;
import java.util.List;

public class LootGenerator {
    public record ItemEntry(String name, String rarity) {
    }

    public record TreasureTier(double minCr, double maxCr, String goldDice, String silverDice,
                               String copperDice, int itemDropChancePercent, List<ItemEntry> itemTable) {
    }

    private final List<TreasureTier> treasureTable = new ArrayList<>();

    public LootGenerator() {
        treasureTable.add(new TreasureTier(
                0.0, 0.5, "1d4", "2d6", "3d6", 25,
                List.of(
                        new ItemEntry("Ржавый кинжал", "Обычный"),
                        new ItemEntry("Мешочек с целебными травами", "Обычный"),
                        new ItemEntry("Медный амулет удачи", "Необычный")
                )
        ));
        treasureTable.add(new TreasureTier(
                0.51, 4.0, "3d6", "4d6", "2d10", 45,
                List.of(
                        new ItemEntry("Зелье лечения", "Обычный"),
                        new ItemEntry("Серебряное кольцо с гранатом", "Необычный"),
                        new ItemEntry("Закалённый длинный меч +1", "Необычный"),
                        new ItemEntry("Свиток огненного шара", "Редкий")
                )
        ));
        treasureTable.add(new TreasureTier(
                4.01, 10.0, "6d10", "5d10", "4d10", 65,
                List.of(
                        new ItemEntry("Кольчуга стража", "Редкий"),
                        new ItemEntry("Плащ защиты", "Редкий"),
                        new ItemEntry("Большое зелье лечения", "Необычный"),
                        new ItemEntry("Рунный боевой молот", "Редкий")
                )
        ));
        treasureTable.add(new TreasureTier(
                10.01, 30.0, "12d10", "10d10", "6d10", 85,
                List.of(
                        new ItemEntry("Клинок драконоборца", "Очень редкий"),
                        new ItemEntry("Доспех неуязвимости", "Легендарный"),
                        new ItemEntry("Корона архимага", "Очень редкий")
                )
        ));
    }

    public void addTreasureTier(TreasureTier tier) {
        if (tier == null || tier.minCr() < 0.0 || tier.maxCr() < tier.minCr()) {
            throw new InvalidStatException("Некорректный диапазон рейтинга опасности в таблице сокровищ.");
        }
        treasureTable.add(tier);
    }

    public Reward generateLoot(EnemyCreature enemy) {
        double cr = enemy.getChallengeRating();
        int xp = enemy.getXpReward();

        TreasureTier matchedTier = null;
        for (TreasureTier tier : treasureTable) {
            if (cr >= tier.minCr() && cr <= tier.maxCr()) {
                matchedTier = tier;
                break;
            }
        }

        if (matchedTier == null && !treasureTable.isEmpty()) {
            matchedTier = treasureTable.get(treasureTable.size() - 1);
        }

        if (matchedTier == null) {
            return new Reward(Coins.ZERO, xp);
        }

        long gold = Math.max(0, DiceUtils.rollDiceFormula(matchedTier.goldDice()));
        long silver = Math.max(0, DiceUtils.rollDiceFormula(matchedTier.silverDice()));
        long copper = Math.max(0, DiceUtils.rollDiceFormula(matchedTier.copperDice()));
        Coins coins = new Coins(gold, silver, copper);

        String itemName = "";
        String itemRarity = "";
        if (!matchedTier.itemTable().isEmpty() && DiceUtils.rollDice(1, 100) <= matchedTier.itemDropChancePercent()) {
            int idx = DiceUtils.rollDice(1, matchedTier.itemTable().size()) - 1;
            ItemEntry entry = matchedTier.itemTable().get(idx);
            itemName = entry.name();
            itemRarity = entry.rarity();
        }

        return new Reward(coins, xp, itemName, itemRarity);
    }
}
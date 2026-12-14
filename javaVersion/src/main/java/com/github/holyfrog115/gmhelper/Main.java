package com.github.holyfrog115.gmhelper;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.*;
import com.github.holyfrog115.gmhelper.utils.MathUtils;

import java.lang.ref.WeakReference;
import java.util.*;
import java.util.function.Function;

public class Main {
    public static void main(String[] args) {
        PlayerCharacter character1 = new PlayerCharacter(10, 10, 10, 14, 12,
                15, "Робослав", 5, 65, "Воин");
        PlayerCharacter character2 = new PlayerCharacter(16, 10, 14, 8, 8,
                10, "Иван-Джон-Пьер", 6, 105, "Варвар");
        PlayerCharacter character3 = new PlayerCharacter(8, 8, 8, 15, 15,
                12, "Нилбог", 4, 32, "Жрец");

        EnemyCreature goblin = new EnemyCreature(
                12, 14, 10, 8, 8, 6, "Гоблин", 7, 0.25, 50, "Гуманоид"
        );
        EnemyCreature orc = new EnemyCreature(
                16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид"
        );

        System.out.println("\n--- ДЕМОНСТРАЦИОННАЯ ПРОГРАММА ДЛЯ ЛР7 ---");

        // 1

        System.out.println("1. Контейнеры");

        // TreeMap (аналог std::map)
        Bestiary bestiary = new Bestiary();
        bestiary.register("Гоблин",
                new EnemyCreature(12, 14, 10, 8, 8, 6, "Гоблин", 7, 0.25, 50, "Гуманоид"));
        bestiary.register("Орк",
                new EnemyCreature(16, 12, 16, 7, 11, 10, "Орк", 15, 0.5, 100, "Гуманоид"));
        bestiary.register("Наемник",
                new PlayerCharacter(14, 12, 14, 10, 10, 10, "Наемник", 3, 30, "Воин"));
        bestiary.printCatalog();

        // ArrayList<BaseCreature> + int[] (в Attributes)
        List<BaseCreature> encounter = new ArrayList<>();
        encounter.add(bestiary.spawn("Наемник", "Стражник Борис"));
        encounter.add(bestiary.spawn("Гоблин", "Гоблин-разведчик"));
        encounter.add(bestiary.spawn("Гоблин", "Гоблин-лучник"));
        encounter.add(bestiary.spawn("Орк", "Орк-воин"));

        // LinkedList (журнал боя внутри TurnTracker)
        TurnTracker<PlayerCharacter> heroesTurn = new TurnTracker<>("Фаза героев");
        heroesTurn.add(character1, 16);
        heroesTurn.add(character2, 12);
        heroesTurn.add(character3, 19);
        TurnTracker<EnemyCreature> enemiesTurn = new TurnTracker<>("Фаза врагов");
        enemiesTurn.add(goblin, 18);
        enemiesTurn.add(orc, 10);
        TurnTracker<BaseCreature> combat = new TurnTracker<>("Засада в лесу", 5);
        combat.mergeFrom(heroesTurn);
        combat.mergeFrom(enemiesTurn);
        combat.runRound();
        combat.printCombatLog();

        // 2 + 4

        System.out.println("\n2+4. Алгоритмы и лямбда-функции в алгоритмах");
        goblin.takeDamage(7);
        orc.takeDamage(5);
        character3.takeDamage(20);

        // min / max
        System.out.println("min + max:");
        combat.findLowestHp();
        combat.findHighestHp();

        // copy_if (stream().filter().toList())
        System.out.println("copy_if (getAliveMembers):");
        Party party = new Party(List.of(character1, character2, character3));
        while (!character1.isDefeated()) {
            character1.takeDamage(300);
        }
        Party partyAlive = new Party(party.getAliveMembers());
        System.out.println("Party:\n" + party);
        System.out.println("PartyAlive:\n" + partyAlive);

        // sort + anyMatch
        party.sortByLevel();
        System.out.println("sort (по убыванию уровня):\n" + party);

        // filter + map
        System.out.println("filter + map (живые участники боя):");
        combat.printAliveSummaries();

        // remove + removeIf
        combat.removeDefeated();
        System.out.println("После removeDefeated осталось участников: " + combat.size());
        combat.printCombatLog();

        // 3

        System.out.println("\n3. sealed interface + switch");

        List<LootReward> chestLoot = List.of(
                new LootReward.CoinsReward(new Coins(4, 2, 5)),
                new LootReward.XpReward(450),
                new LootReward.ItemReward("Кольчуга стража", "Редкий"),
                new LootReward.ItemReward("Каменная статуя дракона", "Уникальный"),
                new LootReward.XpReward(1200)
        );

        System.out.println("Применение наград к " + character1.getName() + ":");
        for (LootReward reward : chestLoot) {
            LootReward.applyLoot(character1, reward);
        }

        // 5

        System.out.println("\n5. Захват переменных");
        int auraBonus = 2; // эффективно финальная переменная

        Function<Integer, Integer> permanentDamage = baseDamage -> baseDamage + auraBonus;
        // auraBonus = 6; //ошибка компиляции

        int baseHit = 10;
        System.out.println("При auraBonus = " + auraBonus + " итоговый урон: " + permanentDamage.apply(baseHit));

        // 6

        System.out.println("\n6. Function<Integer, Integer> в поле:");

        System.out.print("[По умолчанию] Удар на 20:\n  ");
        character2.takeDamage(20);

        character2.setDamagePolicy(damage -> damage / 2);
        System.out.print("[Сопротивление x0.5] Удар на 20:\n  ");
        character2.takeDamage(20);

        character2.setDamagePolicy(damage -> damage * 2);
        System.out.print("[Уязвимость x2] Удар на 20:\n  ");
        character2.takeDamage(20);

        // 7

        System.out.println("\n7. Обобщённый метод (замена обобщённой лямбды)");
        List<Coins> treasury = List.of(new Coins(5, 0, 0), new Coins(1, 4, 2), new Coins(0, 8, 9));
        System.out.println("Вывод List<Coins>:");
        printAll(treasury);
    }

    private static <T> void printAll(Collection<T> items) {
        for (T element : items) {
            System.out.print(element + "; ");
        }
        System.out.println();
    }
}

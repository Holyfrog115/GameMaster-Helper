package com.github.holyfrog115.gmhelper;

import com.github.holyfrog115.gmhelper.exception.DeadCreatureException;
import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.*;
import com.github.holyfrog115.gmhelper.utils.MathUtils;

import java.lang.ref.WeakReference;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.List;

public class Main {
    public static void main(String[] args) {
        // Композиция
        System.out.println("--- КОМПОЗИЦИЯ ---");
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

        System.out.println("\n--- ДЕМОНСТРАЦИОННАЯ ПРОГРАММА ДЛЯ ЛР6 ---");

        System.out.println("1. ПЕРЕГРУЗКА МЕТОДОВ");
        Party party = new Party();
        // Перегрузка 1: добавление одного персонажа
        party.addCharacter(character1);
        // Перегрузка 2: добавление списка персонажей
        party.addCharacter(List.of(character2, character3));
        System.out.println(party);

        // Перегрузка 1: удаление по номеру в группе
        party.removeCharacter(2);
        // Перегрузка 2: удаление по ссылке на объект
        party.removeCharacter(character1);
        System.out.println(party);

        System.out.println("\n2. МЕТОДЫ ВМЕСТО ОПЕРАТОРОВ");
        Coins reward = new Coins(1, 5, 8);
        Coins bonus = new Coins(0, 7, 5);

        Coins total = reward.plus(bonus);
        Coins diff = reward.minus(bonus);
        Coins tripled = bonus.times(3);
        Coins split = total.dividedBy(2);

        System.out.println("reward: " + reward);
        System.out.println("bonus: " + bonus);
        System.out.println("reward + bonus: " + total);
        System.out.println("reward - bonus: " + diff);
        System.out.println("bonus * 3: " + tripled);
        System.out.println("total / 2: " + split);
        System.out.println("reward != bonus: " + !reward.equals(bonus));
        System.out.println("total >= reward: " + (total.compareTo(reward) >= 0));

        System.out.println("\n3. ДОСТУП В ПРЕДЕЛАХ ПАКЕТА (АНАЛОГ friend) И ПОЛИМОРФНЫЙ toString()");
        // CoinsFormatter лежит в том же пакете model и имеет доступ к getTotalCopper()
        System.out.println("Кошелёк: " + CoinsFormatter.formatDetailed(bonus) + " | Награда: " + reward);

        // Полиморфный вывод через список базового типа BaseCreature (вызывается переопределённый toString())
        List<BaseCreature> creatures = List.of(character1, character2, goblin, orc);
        for (BaseCreature creature : creatures) {
            System.out.println(creature);
        }

        System.out.println("\n4. ОБОБЩЁННЫЙ МЕТОД");
        character1.takeDamage(15);
        // Вызов с int - процент оставшегося HP
        double hpPercent = MathUtils.calculatePercent(character1.getCurrentHp(), character1.getMaxHp());
        System.out.printf("HP %s: %.1f%%\n", character1.getName(), hpPercent);

        // Вызов с double - доля CR врага от суммарного CR столкновения
        double totalCr = goblin.getChallengeRating() + orc.getChallengeRating();
        double crShare = MathUtils.calculatePercent(orc.getChallengeRating(), totalCr);
        System.out.printf("Доля CR %s: %.1f%%\n", orc.getName(), crShare);

        // Недопустимые типы — ошибки компиляции (не наследуются от Number):
        // MathUtils.calculatePercent("10", "20");

        System.out.println("\n5. ОБОБЩЁННЫЙ КЛАСС И ОБОБЩЁННЫЙ МЕТОД ВНУТРИ НЕГО");
        TurnTracker<PlayerCharacter> heroesTurn = new TurnTracker<>("Фаза героев");
        heroesTurn.add(character1, 16);
        heroesTurn.add(character2, 12);

        // Точный тип PlayerCharacter - getLevel() доступен напрямую без приведения типов
        System.out.println(heroesTurn.getName() + " (" + heroesTurn.size() + " уч.) - первый: "
                + heroesTurn.get(0).getName() + ", ур. " + heroesTurn.get(0).getLevel());

        TurnTracker<EnemyCreature> enemiesTurn = new TurnTracker<>("Фаза врагов");
        enemiesTurn.add(goblin, 18);
        enemiesTurn.add(orc, 10);

        // Точный тип EnemyCreature - getChallengeRating() доступен напрямую без приведения типов
        System.out.println(enemiesTurn.getName() + " (" + enemiesTurn.size() + " уч.) - первый: "
                + enemiesTurn.get(0).getName() + ", CR " + enemiesTurn.get(0).getChallengeRating());

        // Обобщённый метод mergeFrom<U extends T>
        TurnTracker<BaseCreature> combat = new TurnTracker<>("Засада в лесу");
        combat.mergeFrom(heroesTurn);
        combat.mergeFrom(enemiesTurn);

        System.out.println("Всего в общем трекере \"" + combat.getName() + "\": "
                + combat.getEntries().size() + " уч.");

        combat.runRound();
        goblin.takeDamage(100);
        combat.removeDefeated();
        System.out.println("После раунда " + combat.getRound()
                + " и удаления поверженных осталось участников: " + combat.size());
        combat.runRound();
    }
}

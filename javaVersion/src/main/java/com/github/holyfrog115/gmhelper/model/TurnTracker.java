package com.github.holyfrog115.gmhelper.model;

import java.util.*;

public class TurnTracker<T extends BaseCreature> {
    public record Entry<E extends BaseCreature>(E creature, int initiative) {
    }

    private final String encounterName;
    private final List<Entry<T>> entries = new ArrayList<>();
    private final LinkedList<String> combatLog = new LinkedList<>();
    private final int maxLogSize;
    private int round = 0;

    public TurnTracker(String encounterName) {
        this(encounterName, 5);
    }

    public TurnTracker(String encounterName, int maxLogSize) {
        this.encounterName = encounterName;
        this.maxLogSize = maxLogSize > 0 ? maxLogSize : 1;
    }

    public String getName() {
        return encounterName;
    }

    public int getRound() {
        return round;
    }

    public int size() {
        return entries.size();
    }

    public List<Entry<T>> getEntries() {
        return entries;
    }

    public void add(T creature, int initiative) {
        if (creature == null) {
            return;
        }

        boolean alreadyExists = entries.stream().anyMatch(entry -> entry.creature() == creature);
        if (alreadyExists) {
            return;
        }

        int pos = entries.stream()
                .filter(entry -> entry.initiative() < initiative)
                .findFirst()
                .map(entries::indexOf)
                .orElse(entries.size());

        entries.add(pos, new Entry<>(creature, initiative));
        logEvent(creature.getName() + " вступает в бой (инициатива " + initiative + ")");
    }

    public T get(int index) {
        return entries.get(index).creature();
    }

    public void runRound() {
        round++;
        logEvent("Начался раунд " + round);
        System.out.println("--- " + encounterName + " | Раунд " + round + " ---");
        for (Entry<T> entry : entries) {
            System.out.print(entry.creature().getName() + " [Инициатива " + entry.initiative() + "] ");
            entry.creature().takeTurn();
        }
    }

    public void removeDefeated() {
        entries.stream()
                .filter(entry -> entry.creature().isDefeated())
                .forEach(entry -> logEvent(entry.creature().getName() + " выбывает из боя"));

        entries.removeIf(entry -> entry.creature().isDefeated());
    }

    public List<String> getCombatLog() {
        return combatLog;
    }

    public void logEvent(String message) {
        combatLog.addFirst(message);
        if (combatLog.size() > maxLogSize) {
            combatLog.removeLast();
        }
    }

    public void printCombatLog() {
        System.out.println("Боевой журнал \"" + encounterName + "\" (последние " + combatLog.size() + "):");
        for (String record : combatLog) {
            System.out.println("  - " + record);
        }
    }

    public void findLowestHp() {
        if (entries.isEmpty()) {
            System.out.println("Трекер ходов пуст");
            return;
        }
        Entry<T> minHp = Collections.min(
                entries,
                Comparator.comparingInt(entry -> entry.creature().getCurrentHp())
        );
        System.out.println("Самое раненое существо: " + minHp.creature().getName()
                + " (" + minHp.creature().getCurrentHp() + "/" + minHp.creature().getMaxHp() + " HP)");
    }

    public void findHighestHp() {
        if (entries.isEmpty()) {
            System.out.println("Трекер ходов пуст");
            return;
        }
        Entry<T> maxHp = Collections.max(
                entries,
                Comparator.comparingInt(entry -> entry.creature().getCurrentHp())
        );
        System.out.println("Самое живучее существо: " + maxHp.creature().getName()
                + " (" + maxHp.creature().getCurrentHp() + "/" + maxHp.creature().getMaxHp() + " HP)");
    }

    public void printAliveSummaries() {
        entries.stream()
                .filter(entry -> !entry.creature().isDefeated())
                .map(entry -> entry.creature().getName()
                        + " [Инициатива " + entry.initiative() + "] ("
                        + entry.creature().getCurrentHp() + "/" + entry.creature().getMaxHp() + " HP)")
                .forEach(System.out::println);
    }

    public <U extends T> void mergeFrom(TurnTracker<U> other) {
        if (other == null) {
            return;
        }
        for (Entry<U> entry : other.getEntries()) {
            add(entry.creature(), entry.initiative());
        }
    }
}

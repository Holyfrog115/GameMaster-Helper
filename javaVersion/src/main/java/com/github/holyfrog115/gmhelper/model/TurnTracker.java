package com.github.holyfrog115.gmhelper.model;

import java.util.ArrayList;
import java.util.LinkedList;
import java.util.List;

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

        for (Entry<T> entry : entries) {
            if (entry.creature() == creature) {
                return;
            }
        }

        int pos = 0;
        while (pos < entries.size() && entries.get(pos).initiative() >= initiative) {
            pos++;
        }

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
        int i = 0;
        while (i < entries.size()) {
            if (entries.get(i).creature().isDefeated()) {
                logEvent(entries.get(i).creature().getName() + " выбывает из боя");
                entries.remove(i);
            } else {
                i++;
            }
        }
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

    public <U extends T> void mergeFrom(TurnTracker<U> other) {
        if (other == null) {
            return;
        }
        for (Entry<U> entry : other.getEntries()) {
            add(entry.creature(), entry.initiative());
        }
    }
}

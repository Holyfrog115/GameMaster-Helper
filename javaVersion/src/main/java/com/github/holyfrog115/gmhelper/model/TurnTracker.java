package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.utils.ConsoleUI;

import java.util.ArrayList;
import java.util.Collections;
import java.util.Comparator;
import java.util.LinkedList;
import java.util.List;

public class TurnTracker<T extends BaseCreature> {
    public record Entry<E extends BaseCreature>(E creature, int initiative) {
    }

    private String encounterName;
    private final List<Entry<T>> entries = new ArrayList<>();
    private final LinkedList<String> combatLog = new LinkedList<>();
    private final int maxLogSize;
    private int round = 0;
    private int currentTurnIndex = 0;
    private boolean isActive = false;

    public TurnTracker() {
        this("Боевое столкновение", 30);
    }

    public TurnTracker(String encounterName) {
        this(encounterName, 30);
    }

    public TurnTracker(String encounterName, int maxLogSize) {
        this.encounterName = encounterName;
        this.maxLogSize = Math.max(maxLogSize, 1);
    }

    public String getName() {
        return encounterName;
    }

    public void setName(String encounterName) {
        this.encounterName = encounterName;
    }

    public int getRound() {
        return round;
    }

    public boolean isActive() {
        return isActive;
    }

    public int size() {
        return entries.size();
    }

    public boolean isEmpty() {
        return entries.isEmpty();
    }

    public List<Entry<T>> getEntries() {
        return Collections.unmodifiableList(entries);
    }

    public void clear() {
        entries.clear();
        combatLog.clear();
        round = 0;
        currentTurnIndex = 0;
        isActive = false;
    }

    public void add(T creature, int initiative) {
        if (creature == null) {
            return;
        }

        boolean alreadyExists = entries.stream().anyMatch(entry -> entry.creature() == creature);
        if (alreadyExists) {
            if (isActive) {
                throw new GameRuleException(
                        "Нельзя изменять инициативу участника \"" + creature.getName() + "\" после начала боя.");
            }
            return;
        }

        int insertIndex = entries.size();
        for (int i = 0; i < entries.size(); i++) {
            if (entries.get(i).initiative() < initiative) {
                insertIndex = i;
                break;
            }
        }

        entries.add(insertIndex, new Entry<>(creature, initiative));

        if (isActive && insertIndex <= currentTurnIndex) {
            currentTurnIndex++;
        }

        logEvent(creature.getName() + " вступает в бой (инициатива " + initiative + ")");
    }

    public T get(int index) {
        return entries.get(index).creature();
    }

    public T findByName(String name) {
        return entries.stream()
                .filter(entry -> entry.creature() != null && entry.creature().getName().equals(name))
                .map(Entry::creature)
                .findFirst()
                .orElse(null);
    }

    public void startCombat() {
        if (entries.isEmpty()) {
            throw new GameRuleException("Невозможно начать бой: в трекере ходов нет участников.");
        }
        isActive = true;
        round = 1;
        currentTurnIndex = 0;
        logEvent("Бой \"" + encounterName + "\" начался. Раунд 1.");
    }

    public T getCurrentActor() {
        if (!isActive || entries.isEmpty() || currentTurnIndex < 0 || currentTurnIndex >= entries.size()) {
            return null;
        }
        return entries.get(currentTurnIndex).creature();
    }

    public int getCurrentInitiative() {
        if (!isActive || entries.isEmpty() || currentTurnIndex < 0 || currentTurnIndex >= entries.size()) {
            return 0;
        }
        return entries.get(currentTurnIndex).initiative();
    }

    public void removeDefeated() {
        int i = 0;
        while (i < entries.size()) {
            T creature = entries.get(i).creature();
            if (creature == null || creature.isDefeated()) {
                if (creature != null) {
                    logEvent(creature.getName() + " выбывает из боя");
                }
                entries.remove(i);
                if (i <= currentTurnIndex) {
                    currentTurnIndex--;
                }
            } else {
                i++;
            }
        }
    }

    public String nextTurn() {
        if (!isActive) {
            throw new GameRuleException("Бой ещё не начат или уже завершён.");
        }

        T finishingActor = getCurrentActor();
        if (finishingActor != null) {
            finishingActor.removeExpiredConditions();
        }

        removeDefeated();

        if (entries.isEmpty()) {
            isActive = false;
            logEvent("Бой завершён: в трекере не осталось участников.");
            return "В трекере не осталось активных участников.";
        }

        currentTurnIndex++;
        if (currentTurnIndex >= entries.size()) {
            currentTurnIndex = 0;
            round++;
            logEvent("Начался раунд " + round);
        }

        T nextActor = getCurrentActor();
        StringBuilder sb = new StringBuilder();
        sb.append("Раунд ").append(round)
                .append(" | Ход: ").append(nextActor.getName())
                .append(" [Инициатива ").append(getCurrentInitiative()).append("]");
        if (!nextActor.canAct()) {
            sb.append(" (не может действовать в текущем состоянии)");
        }

        String msg = sb.toString();
        logEvent(msg);
        return msg;
    }

    public void endCombat() {
        if (isActive) {
            isActive = false;
            logEvent("Бой \"" + encounterName + "\" завершён.");
        }
    }

    public List<String> getCombatLog() {
        return Collections.unmodifiableList(combatLog);
    }

    public void logEvent(String message) {
        combatLog.addFirst(message);
        if (combatLog.size() > maxLogSize) {
            combatLog.removeLast();
        }
    }

    public String formatCombatLog() {
        StringBuilder sb = new StringBuilder();
        sb.append("Боевой журнал \"").append(encounterName)
                .append("\" (записей: ").append(combatLog.size()).append("):\n");
        for (String record : combatLog) {
            sb.append("  - ").append(record).append("\n");
        }
        return sb.toString();
    }

    public T findLowestHp() {
        if (entries.isEmpty()) {
            return null;
        }
        return Collections.min(entries, Comparator.comparingInt(e -> e.creature().getCurrentHp())).creature();
    }

    public T findHighestHp() {
        if (entries.isEmpty()) {
            return null;
        }
        return Collections.max(entries, Comparator.comparingInt(e -> e.creature().getCurrentHp())).creature();
    }

    public List<String> getAliveSummaries() {
        return entries.stream()
                .filter(entry -> !entry.creature().isDefeated())
                .map(entry -> entry.creature().getName()
                        + " [Инициатива " + entry.initiative() + "] ("
                        + entry.creature().getCurrentHp() + "/" + entry.creature().getMaxHp() + " HP)")
                .toList();
    }

    public String formatQueue() {
        StringBuilder sb = new StringBuilder();
        sb.append(ConsoleUI.BOLD).append(ConsoleUI.CYAN)
                .append("=== ").append(encounterName).append(" | Раунд ").append(round).append(" ===")
                .append(ConsoleUI.RESET).append("\n");
        sb.append(ConsoleUI.DIM)
                .append("   #  Иниц  ").append(ConsoleUI.padRight("Имя", 22)).append("  КЗ   Здоровье")
                .append(ConsoleUI.RESET).append("\n");

        for (int i = 0; i < entries.size(); i++) {
            Entry<T> entry = entries.get(i);
            T c = entry.creature();
            boolean current = isActive && (i == currentTurnIndex);

            sb.append(current ? (ConsoleUI.YELLOW + ConsoleUI.BOLD + "-> ") : "   ");
            sb.append(ConsoleUI.padLeft(String.valueOf(i + 1), 2)).append("  ");
            sb.append(ConsoleUI.padLeft(String.valueOf(entry.initiative()), 4)).append("  ");
            sb.append(ConsoleUI.padRight(c.getName(), 22)).append("  ");
            sb.append(ConsoleUI.padLeft(String.valueOf(c.getArmorClass()), 2)).append("   ");
            if (current) {
                sb.append(ConsoleUI.RESET);
            }

            sb.append(ConsoleUI.healthBar(c.getCurrentHp(), c.getMaxHp()))
                    .append(" ").append(c.getCurrentHp()).append("/").append(c.getMaxHp());

            if (c.isDefeated()) {
                sb.append(" ").append(ConsoleUI.RED).append("[Мёртв]").append(ConsoleUI.RESET);
            } else if (c.getCurrentHp() == 0) {
                sb.append(" ").append(ConsoleUI.YELLOW).append("[Без сознания]").append(ConsoleUI.RESET);
            }

            if (!c.getConditions().isEmpty()) {
                sb.append(" ").append(ConsoleUI.YELLOW);
                for (Condition cond : c.getConditions()) {
                    sb.append("[").append(cond.describe()).append("] ");
                }
                sb.append(ConsoleUI.RESET);
            }

            sb.append("\n");
        }
        return sb.toString();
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
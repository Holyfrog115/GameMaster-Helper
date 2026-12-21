package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Objects;

public class Condition {
    private final String name;
    private int remainingRounds;
    private final boolean blocksActions;

    public Condition(String name, int durationRounds, boolean blocksActions) {
        if (name == null || name.isEmpty()) {
            throw new InvalidStatException("Название состояния не может быть пустым.");
        }
        if (durationRounds < 1) {
            throw new InvalidStatException("Длительность состояния должна быть >= 1 раунда.");
        }
        this.name = name;
        this.remainingRounds = durationRounds;
        this.blocksActions = blocksActions;
    }

    public Condition(String name, int durationRounds) {
        this(name, durationRounds, false);
    }

    public Condition(Condition other) {
        this.name = other.name;
        this.remainingRounds = other.remainingRounds;
        this.blocksActions = other.blocksActions;
    }

    public String getName() {
        return name;
    }

    public int getRemainingRounds() {
        return remainingRounds;
    }

    public boolean blocksActions() {
        return blocksActions;
    }

    public void decreaseDuration() {
        if (remainingRounds > 0) {
            remainingRounds--;
        }
    }

    public boolean isExpired() {
        return remainingRounds <= 0;
    }

    public String describe() {
        return name + " (" + remainingRounds + " р." + (blocksActions ? ", блокирует действия" : "") + ")";
    }

    @Override
    public String toString() {
        return describe();
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj == null || getClass() != obj.getClass()) {
            return false;
        }
        Condition other = (Condition) obj;
        return remainingRounds == other.remainingRounds
                && blocksActions == other.blocksActions
                && Objects.equals(name, other.name);
    }

    @Override
    public int hashCode() {
        return Objects.hash(name, remainingRounds, blocksActions);
    }
}
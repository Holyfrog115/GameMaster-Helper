package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

public abstract class Ability {
    protected final String name;
    private final boolean requiresSlot;

    protected Ability(String name, boolean requiresSlot) {
        if (name == null || name.isEmpty()) {
            throw new InvalidStatException("Название способности не может быть пустым.");
        }
        this.name = name;
        this.requiresSlot = requiresSlot;
    }

    public String getName() {
        return name;
    }

    public boolean requiresSlot() {
        return requiresSlot;
    }

    public abstract ActionResult apply(BaseCreature actor, BaseCreature target);

    public abstract String describe();
}
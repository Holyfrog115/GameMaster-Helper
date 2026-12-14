package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Map;
import java.util.TreeMap;

public class Bestiary {
    private final Map<String, BaseCreature> templates = new TreeMap<>();

    public void register(String key, BaseCreature prototype) {
        if (key == null) {
            throw new InvalidStatException("Ключ шаблона не может быть пустым.");
        }
        if (prototype == null) {
            throw new InvalidStatException("Шаблон существа не может быть пустым.");
        }
        templates.put(key, prototype);
    }

    public boolean contains(String key) {
        return key != null && templates.containsKey(key);
    }

    public int size() {
        return templates.size();
    }

    public BaseCreature spawn(String key) {
        BaseCreature prototype = (key != null) ? templates.get(key) : null;
        if (prototype == null) {
            throw new GameRuleException("Шаблон существа \"" + key + "\" не найден в бестиарии.");
        }
        return prototype.clone();
    }

    public BaseCreature spawn(String key, String customName) {
        BaseCreature creature = spawn(key);
        creature.setName(customName);
        return creature;
    }

    public void remove(String key) {
        if (key != null) {
            templates.remove(key);
        }
    }

    public void printCatalog() {
        System.out.println("Бестиарий (всего " + templates.size() + "):");
        templates.forEach((key, prototype) ->
                System.out.println("  [" + key + "] -> " + prototype.getName()
                        + " (" + prototype.getClass().getSimpleName()
                        + ", HP: " + prototype.getCurrentHp() + "/" + prototype.getMaxHp() + ")"));
    }
}

package com.github.holyfrog115.gmhelper.repository;

import com.github.holyfrog115.gmhelper.exception.GameRuleException;
import com.github.holyfrog115.gmhelper.exception.InvalidStatException;
import com.github.holyfrog115.gmhelper.model.BaseCreature;

import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import java.util.TreeMap;

public class Bestiary {
    private final Map<String, BaseCreature> templates = new TreeMap<>();

    public void register(String key, BaseCreature prototype) {
        if (key == null || key.isEmpty()) {
            throw new InvalidStatException("Ключ шаблона существа не может быть пустым.");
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

    public List<String> getKeys() {
        return new ArrayList<>(templates.keySet());
    }

    public BaseCreature findTemplate(String key) {
        return (key != null) ? templates.get(key) : null;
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

    public String formatCatalog() {
        StringBuilder sb = new StringBuilder();
        sb.append("Бестиарий (всего ").append(templates.size()).append("):\n");
        templates.forEach((key, prototype) ->
                sb.append("  [").append(key).append("] -> ").append(prototype.describe()).append("\n"));
        return sb.toString();
    }

    public void printCatalog() {
        System.out.print(formatCatalog());
    }
}
package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Locale;

public enum DamageType {
    BLUDGEONING("Дробящий"),
    PIERCING("Колющий"),
    SLASHING("Рубящий"),
    FIRE("Огонь"),
    COLD("Холод"),
    POISON("Яд"),
    ACID("Кислота"),
    LIGHTNING("Электричество"),
    THUNDER("Звук"),
    RADIANT("Излучение"),
    NECROTIC("Некротический"),
    PSYCHIC("Психический"),
    FORCE("Силовой");

    private final String displayName;

    DamageType(String displayName) {
        this.displayName = displayName;
    }

    public String getDisplayName() {
        return displayName;
    }

    @Override
    public String toString() {
        return displayName;
    }

    public static DamageType parse(String raw) {
        if (raw == null) {
            throw new InvalidStatException("Неизвестный тип урона: null.");
        }
        String key = raw.toLowerCase(Locale.ROOT);
        return switch (key) {
            case "bludgeoning", "дробящий" -> BLUDGEONING;
            case "piercing", "колющий" -> PIERCING;
            case "slashing", "рубящий" -> SLASHING;
            case "fire", "огонь" -> FIRE;
            case "cold", "холод" -> COLD;
            case "poison", "яд" -> POISON;
            case "acid", "кислота" -> ACID;
            case "lightning", "электричество" -> LIGHTNING;
            case "thunder", "звук" -> THUNDER;
            case "radiant", "излучение" -> RADIANT;
            case "necrotic", "некротический" -> NECROTIC;
            case "psychic", "психический" -> PSYCHIC;
            case "force", "силовой" -> FORCE;
            default -> throw new InvalidStatException("Неизвестный тип урона: \"" + raw + "\".");
        };
    }
}
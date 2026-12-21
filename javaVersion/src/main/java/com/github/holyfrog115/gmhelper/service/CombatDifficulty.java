package com.github.holyfrog115.gmhelper.service;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Locale;

public enum CombatDifficulty {
    EASY("Лёгкая"),
    MEDIUM("Средняя"),
    HARD("Сложная"),
    DEADLY("Смертельная");

    private final String displayName;

    CombatDifficulty(String displayName) {
        this.displayName = displayName;
    }

    public String getDisplayName() {
        return displayName;
    }

    @Override
    public String toString() {
        return displayName;
    }

    public static CombatDifficulty parse(String raw) {
        if (raw == null) {
            throw new InvalidStatException("Неизвестная сложность боя: null.");
        }
        String key = raw.toLowerCase(Locale.ROOT);
        return switch (key) {
            case "easy", "лёгкая", "легкая" -> EASY;
            case "medium", "средняя" -> MEDIUM;
            case "hard", "сложная" -> HARD;
            case "deadly", "смертельная" -> DEADLY;
            default -> throw new InvalidStatException(
                    "Неизвестная сложность боя: \"" + raw + "\". Доступно: легкая, средняя, сложная, смертельная.");
        };
    }
}
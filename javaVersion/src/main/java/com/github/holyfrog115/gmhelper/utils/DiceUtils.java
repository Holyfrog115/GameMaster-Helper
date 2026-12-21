package com.github.holyfrog115.gmhelper.utils;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Locale;
import java.util.concurrent.ThreadLocalRandom;

public final class DiceUtils {
    private DiceUtils() {
    }

    private static int parseIntStrict(String text) {
        if (text == null || text.isEmpty()) {
            throw new InvalidStatException("Пустое число в формуле кубиков.");
        }

        int numStart = (text.charAt(0) == '+' || text.charAt(0) == '-') ? 1 : 0;
        if (numStart == text.length()) {
            throw new InvalidStatException("Некорректное число в формуле кубиков: \"" + text + "\".");
        }

        for (int i = numStart; i < text.length(); i++) {
            char ch = text.charAt(i);
            if (ch < '0' || ch > '9') {
                throw new InvalidStatException("Некорректное число в формуле кубиков: \"" + text + "\".");
            }
        }

        try {
            return Integer.parseInt(text);
        } catch (NumberFormatException ex) {
            throw new InvalidStatException("Некорректное число в формуле кубиков: \"" + text + "\".");
        }
    }

    public static int rollDice(int count, int sides, int modifier) {
        if (count < 1 || sides < 1) {
            throw new InvalidStatException("Количество кубиков и граней должно быть >= 1.");
        }

        int total = modifier;
        ThreadLocalRandom rng = ThreadLocalRandom.current();
        for (int i = 0; i < count; i++) {
            total += 1 + rng.nextInt(sides);
        }
        return total;
    }

    public static int rollDice(int count, int sides) {
        return rollDice(count, sides, 0);
    }

    public static int rollD20() {
        return rollDice(1, 20, 0);
    }

    public static int rollDiceFormula(String formula) {
        if (formula == null) {
            throw new InvalidStatException("Формула кубиков не может быть пустой.");
        }

        StringBuilder cleanedBuilder = new StringBuilder(formula.length());
        for (int i = 0; i < formula.length(); i++) {
            char ch = formula.charAt(i);
            if (!Character.isWhitespace(ch)) {
                cleanedBuilder.append(ch);
            }
        }

        String cleaned = cleanedBuilder.toString().toLowerCase(Locale.ROOT);
        if (cleaned.isEmpty()) {
            throw new InvalidStatException("Формула кубиков не может быть пустой.");
        }

        int dPos = cleaned.indexOf('d');
        if (dPos < 0) {
            return parseIntStrict(cleaned);
        }

        int count = (dPos == 0) ? 1 : parseIntStrict(cleaned.substring(0, dPos));

        int modPos = -1;
        for (int i = dPos + 1; i < cleaned.length(); i++) {
            char ch = cleaned.charAt(i);
            if (ch == '+' || ch == '-') {
                modPos = i;
                break;
            }
        }

        String sidesPart = (modPos < 0) ? cleaned.substring(dPos + 1) : cleaned.substring(dPos + 1, modPos);
        int sides = parseIntStrict(sidesPart);
        int modifier = (modPos < 0) ? 0 : parseIntStrict(cleaned.substring(modPos));

        return rollDice(count, sides, modifier);
    }
}
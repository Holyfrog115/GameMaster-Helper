package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Arrays;
import java.util.Objects;

public class Attributes implements AutoCloseable {
    private static final int STR = 0;
    private static final int DEX = 1;
    private static final int CON = 2;
    private static final int INT = 3;
    private static final int WIS = 4;
    private static final int CHA = 5;

    private final int[] scores;

    public Attributes(int strength, int dexterity, int constitution, int intelligence, int wisdom, int charisma) {
        this.scores = new int[]{
                validAttribute(strength),
                validAttribute(dexterity),
                validAttribute(constitution),
                validAttribute(intelligence),
                validAttribute(wisdom),
                validAttribute(charisma)
        };
        System.out.println("Объект класса Attributes создан");
    }

    public Attributes(Attributes other) {
        this.scores = other.scores.clone();
        System.out.println("Объект класса Attributes создан");
    }

    @Override
    public void close() {
        System.out.println("Ресурс объекта класса Attributes закрыт");
    }

    // get методы

    public int getStrength() {
        return scores[STR];
    }

    public int getDexterity() {
        return scores[DEX];
    }

    public int getCharisma() {
        return scores[CHA];
    }

    public int getConstitution() {
        return scores[CON];
    }

    public int getIntelligence() {
        return scores[INT];
    }

    public int getWisdom() {
        return scores[WIS];
    }

    public int[] getScores() {
        return scores;
    }

    // set методы

    public void setCharisma(int charisma) {
        scores[CHA] = validAttribute(charisma);
    }

    public void setConstitution(int constitution) {
        scores[CON] = validAttribute(constitution);
    }

    public void setDexterity(int dexterity) {
        scores[DEX] = validAttribute(dexterity);
    }

    public void setIntelligence(int intelligence) {
        scores[INT] = validAttribute(intelligence);
    }

    public void setStrength(int strength) {
        scores[STR] = validAttribute(strength);
    }

    public void setWisdom(int wisdom) {
        scores[WIS] = validAttribute(wisdom);
    }

    public int calculateModifier(String attribute) {
        attribute = attribute.toLowerCase();
        return switch (attribute) {
            case "str", "strength" -> (scores[STR] - 10) / 2;
            case "dex", "dexterity" -> (scores[DEX] - 10) / 2;
            case "con", "constitution" -> (scores[CON] - 10) / 2;
            case "int", "intelligence" -> (scores[INT] - 10) / 2;
            case "wis", "wisdom" -> (scores[WIS] - 10) / 2;
            case "cha", "charisma" -> (scores[CHA] - 10) / 2;
            default -> 0;
        };
    }

    public int calculateCarryingCapacity() {
        return scores[STR] * 15;
    }

    private int validAttribute(int attribute) {
        if (attribute < 1 || attribute > 20) {
            throw new InvalidStatException("Значение характеристики должно быть от 1 до 20 (передано: " + attribute + ").");
        }
        return attribute;
    }

    @Override
    public String toString() {
        return """
           +-----+-----+-----+-----+-----+-----+
           | СИЛ | ЛОВ | ТЕЛ | ИНТ | МУД | ХАР |
           +-----+-----+-----+-----+-----+-----+
           | %3d | %3d | %3d | %3d | %3d | %3d |
           +-----+-----+-----+-----+-----+-----+""".formatted(scores[STR], scores[DEX],
                                                              scores[CON], scores[INT],
                                                              scores[WIS], scores[CHA]);
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj == null || getClass() != obj.getClass()) {
            return false;
        }
        Attributes other = (Attributes) obj;
        return Arrays.equals(scores, other.scores);
    }

    @Override
    public int hashCode() {
        return Objects.hash(scores[STR], scores[DEX], scores[CON], scores[INT], scores[WIS], scores[CHA]);
    }
}

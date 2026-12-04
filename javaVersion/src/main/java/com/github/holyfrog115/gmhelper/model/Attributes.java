package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.Objects;

public class Attributes implements AutoCloseable {
    private int strength;
    private int dexterity;
    private int constitution;
    private int intelligence;
    private int wisdom;
    private int charisma;

    public Attributes(int strength, int dexterity, int constitution, int intelligence, int wisdom, int charisma) {
        this.strength = validAttribute(strength);
        this.dexterity = validAttribute(dexterity);
        this.constitution = validAttribute(constitution);
        this.intelligence = validAttribute(intelligence);
        this.wisdom = validAttribute(wisdom);
        this.charisma = validAttribute(charisma);
        System.out.println("Объект класса Attributes создан");
    }

    public Attributes(Attributes other) {
        this.strength = validAttribute(other.strength);
        this.dexterity = validAttribute(other.dexterity);
        this.constitution = validAttribute(other.constitution);
        this.intelligence = validAttribute(other.intelligence);
        this.wisdom = validAttribute(other.wisdom);
        this.charisma = validAttribute(other.charisma);
        System.out.println("Объект класса Attributes создан");
    }

    @Override
    public void close() {
        System.out.println("Ресурс объекта класса Attributes закрыт");
    }

    // get методы

    public int getStrength() {
        return strength;
    }

    public int getDexterity() {
        return dexterity;
    }

    public int getCharisma() {
        return charisma;
    }

    public int getConstitution() {
        return constitution;
    }

    public int getIntelligence() {
        return intelligence;
    }

    public int getWisdom() {
        return wisdom;
    }

    // set методы

    public void setCharisma(int charisma) {
        this.charisma = validAttribute(charisma);
    }

    public void setConstitution(int constitution) {
        this.constitution = validAttribute(constitution);
    }

    public void setDexterity(int dexterity) {
        this.dexterity = validAttribute(dexterity);
    }

    public void setIntelligence(int intelligence) {
        this.intelligence = validAttribute(intelligence);
    }

    public void setStrength(int strength) {
        this.strength = validAttribute(strength);
    }

    public void setWisdom(int wisdom) {
        this.wisdom = validAttribute(wisdom);
    }

    public int calculateModifier(String attribute) {
        attribute = attribute.toLowerCase();
        return switch (attribute) {
            case "str", "strength" -> (strength - 10) / 2;
            case "dex", "dexterity" -> (dexterity - 10) / 2;
            case "con", "constitution" -> (constitution - 10) / 2;
            case "int", "intelligence" -> (intelligence - 10) / 2;
            case "wis", "wisdom" -> (wisdom - 10) / 2;
            case "cha", "charisma" -> (charisma - 10) / 2;
            default -> 0;
        };
    }

    public int calculateCarryingCapacity() {
        return strength * 15;
    }

    private int validAttribute(int attribute) {
        if (attribute < 1 || attribute > 20) {
            throw new InvalidStatException("Значение характеристики должно быть от 1 до 20 (передано: \" + attribute + \").");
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
           +-----+-----+-----+-----+-----+-----+""".formatted(strength, dexterity, constitution, intelligence, wisdom, charisma);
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
        return strength == other.strength
                && dexterity == other.dexterity
                && constitution == other.constitution
                && intelligence == other.intelligence
                && wisdom == other.wisdom
                && charisma == other.charisma;
    }

    @Override
    public int hashCode() {
        return Objects.hash(strength, dexterity, constitution, intelligence, wisdom, charisma);
    }
}

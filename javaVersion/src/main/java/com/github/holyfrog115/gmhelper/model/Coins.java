package com.github.holyfrog115.gmhelper.model;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

public class Coins implements Comparable<Coins> {
    public static final Coins ZERO = new Coins(0, 0, 0);

    private final long copper;

    public Coins() {
        this(0, 0, 0);
    }

    public Coins(long gold) {
        this(gold, 0, 0);
    }

    public Coins(long gold, long silver) {
        this(gold, silver, 0);
    }

    public Coins(long gold, long silver, long copper) {
        this.copper = gold * 100 + silver * 10 + copper;
    }

    public long getTotalCopper() {
        return copper;
    }

    public Coins plus(Coins other) {
        return new Coins(0, 0, this.copper + other.copper);
    }

    public Coins minus(Coins other) {
        return new Coins(0, 0, this.copper - other.copper);
    }

    public Coins times(int count) {
        return new Coins(0, 0, this.copper * count);
    }

    public Coins dividedBy(int count) {
        if (count == 0) {
            throw new InvalidStatException("Деление на 0.");
        }
        return new Coins(0, 0, this.copper / count);
    }

    @Override
    public int compareTo(Coins other) {
        return Long.compare(this.copper, other.copper);
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) {
            return true;
        }
        if (obj == null || getClass() != obj.getClass()) {
            return false;
        }
        Coins other = (Coins) obj;
        return copper == other.copper;
    }

    @Override
    public int hashCode() {
        return Long.hashCode(copper);
    }

    @Override
    public String toString() {
        long gold = this.copper / 100;
        long silver = (this.copper % 100) / 10;
        long copper = this.copper % 10;
        return gold + " ЗМ, " + silver + " СМ, " + copper + " ММ";
    }
}
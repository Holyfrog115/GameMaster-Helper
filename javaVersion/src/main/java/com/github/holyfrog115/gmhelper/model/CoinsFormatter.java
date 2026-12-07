package com.github.holyfrog115.gmhelper.model;

public class CoinsFormatter {
    public static String formatDetailed(Coins coins) {
        long total = coins.getTotalCopper();
        return coins + " (всего " + total + " ММ)";
    }
}

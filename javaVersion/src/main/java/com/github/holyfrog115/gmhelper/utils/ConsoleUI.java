package com.github.holyfrog115.gmhelper.utils;

public final class ConsoleUI {
    public static final String RESET = "\033[0m";
    public static final String BOLD = "\033[1m";
    public static final String DIM = "\033[2m";
    public static final String RED = "\033[31m";
    public static final String GREEN = "\033[32m";
    public static final String YELLOW = "\033[33m";
    public static final String CYAN = "\033[36m";
    public static final String CLEAR_SCREEN = "\033[2J\033[H";

    private ConsoleUI() {
    }

    public static String padRight(String text, int width) {
        if (text.length() >= width) {
            return text;
        }
        return text + " ".repeat(width - text.length());
    }

    public static String padLeft(String text, int width) {
        if (text.length() >= width) {
            return text;
        }
        return " ".repeat(width - text.length()) + text;
    }

    public static String healthBar(int currentHp, int maxHp) {
        return healthBar(currentHp, maxHp, 8);
    }

    public static String healthBar(int currentHp, int maxHp, int width) {
        int safeMax = (maxHp <= 0) ? 1 : maxHp;
        double ratio = Math.max(0.0, Math.min(1.0, (double) currentHp / safeMax));
        int filled = (int) (ratio * width + 0.5);
        if (currentHp > 0 && filled == 0) {
            filled = 1;
        }

        String color = GREEN;
        if (currentHp <= 0) {
            color = DIM;
        } else if (ratio <= 0.35) {
            color = RED;
        } else if (ratio <= 0.65) {
            color = YELLOW;
        }

        StringBuilder bar = new StringBuilder(color).append('[');
        for (int i = 0; i < width; i++) {
            bar.append(i < filled ? '█' : '░');
        }
        bar.append(']').append(RESET);
        return bar.toString();
    }
}
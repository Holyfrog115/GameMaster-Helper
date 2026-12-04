package com.github.holyfrog115.gmhelper.utils;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

public class MathUtils {
    public static <T extends Number> double calculatePercent(T part, T whole) {
        double wholeVal = whole.doubleValue();
        if (wholeVal == 0.0) {
            throw new InvalidStatException("Знаменатель не может быть равен нулю.");
        }

        return 100.0 * part.doubleValue() / wholeVal;
    }
}

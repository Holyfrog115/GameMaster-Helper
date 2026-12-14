package com.github.holyfrog115.gmhelper.utils;

import com.github.holyfrog115.gmhelper.exception.InvalidStatException;

import java.util.List;

public class MathUtils {
    public static <T extends Number> double calculatePercent(T part, T whole) {
        double wholeVal = whole.doubleValue();
        if (wholeVal == 0.0) {
            throw new InvalidStatException("Знаменатель не может быть равен нулю.");
        }

        return 100.0 * part.doubleValue() / wholeVal;
    }

    public static double calculateAverage(List<Integer> values) {
        if (values == null || values.isEmpty()) {
            throw new InvalidStatException("Невозможно вычислить среднее для пустой последовательности.");
        }

        long sum = 0;
        for (int value : values) {
            sum += value;
        }
        return (double) sum / values.size();
    }
}

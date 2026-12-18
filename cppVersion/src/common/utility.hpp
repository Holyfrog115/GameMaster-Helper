#pragma once
#include "common/exceptions.hpp"
#include <concepts>
#include <span>
#include <string>

std::string LowerString(const std::string& str);
int RollD20();
int RollDice(int count, int sides, int modifier = 0);
int RollDiceFormula(const std::string& formula);
double CalculateAverage(std::span<const int> values);

template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;
template <Numeric T> double CalculatePercent(T part, T whole)
{
    if (whole == 0)
    {
        throw InvalidStatException("Знаменатель не может быть равен нулю.");
    }
    return 100.0 * static_cast<double>(part) / static_cast<double>(whole);
}
#include "utility.hpp"
#include "exceptions.hpp"
#include <random>
#include <span>
#include <string>

std::string LowerString(const std::string& str)
{
    std::string loweredString;
    loweredString.reserve(str.length());
    for (char letter : str)
    {
        loweredString += std::tolower(letter);
    }

    return loweredString;
}

int RollD20()
{
    static std::random_device rd;
    static std::mt19937 generator(rd());
    std::uniform_int_distribution<int> d20(1, 20);

    return d20(generator);
}

double CalculateAverage(std::span<const int> values)
{
    if (values.empty())
    {
        throw InvalidStatException("Невозможно вычислить среднее для пустой последовательности.");
    }

    long long sum = 0;
    for (int value : values)
    {
        sum += value;
    }
    return static_cast<double>(sum) / static_cast<double>(values.size());
}
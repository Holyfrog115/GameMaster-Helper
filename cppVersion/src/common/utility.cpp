#include "common/utility.hpp"
#include "common/exceptions.hpp"
#include <cctype>
#include <charconv>
#include <random>
#include <span>
#include <string>

std::mt19937& GetRng()
{
    static std::random_device rd;
    static std::mt19937 generator(rd());
    return generator;
}

int ParseIntStrict(std::string_view text)
{
    if (text.empty())
    {
        throw InvalidStatException("Пустое число в формуле кубиков.");
    }

    const char* begin = text.data();
    const char* end   = text.data() + text.size();
    if (*begin == '+')
    {
        ++begin;
    }
    if (begin == end)
    {
        throw InvalidStatException("Некорректное число в формуле кубиков: \"" + std::string(text) + "\".");
    }

    int value      = 0;
    auto [ptr, ec] = std::from_chars(begin, end, value);
    if (ec != std::errc{} || ptr != end)
    {
        throw InvalidStatException("Некорректное число в формуле кубиков: \"" + std::string(text) + "\".");
    }

    return value;
}

std::string LowerString(const std::string& str)
{
    std::string result;

    for (std::size_t i = 0; i < str.size(); ++i)
    {
        auto c = static_cast<unsigned char>(str[i]);

        if (c >= 'A' && c <= 'Z')
        {
            result.push_back(static_cast<char>(c + ('a' - 'A')));
            continue;
        }

        if (c == 0xD0 && i + 1 < str.size())
        {
            auto next = static_cast<unsigned char>(str[i + 1]);

            if (next >= 0x90 && next <= 0x9F) // А–П -> а–п
            {
                result.push_back(static_cast<char>(0xD0));
                result.push_back(static_cast<char>(next + 0x20));
                ++i;
                continue;
            }
            if (next >= 0xA0 && next <= 0xAF) // Р–Я -> р–я
            {
                result.push_back(static_cast<char>(0xD1));
                result.push_back(static_cast<char>(next - 0x20));
                ++i;
                continue;
            }
            if (next == 0x81) // Ё -> ё
            {
                result.push_back(static_cast<char>(0xD1));
                result.push_back(static_cast<char>(0x91));
                ++i;
                continue;
            }
        }

        result.push_back(static_cast<char>(c));
    }

    return result;
}

int RollDice(int count, int sides, int modifier)
{
    if (count < 1 || sides < 1)
    {
        throw InvalidStatException("Количество кубиков и граней должно быть >= 1.");
    }

    std::uniform_int_distribution<int> dist(1, sides);
    int total = modifier;
    for (int i = 0; i < count; ++i)
    {
        total += dist(GetRng());
    }

    return total;
}

int RollD20()
{
    return RollDice(1, 20);
}

int RollDiceFormula(const std::string& formula)
{
    std::string cleaned;
    cleaned.reserve(formula.size());
    for (char ch : formula)
    {
        if (!std::isspace(static_cast<unsigned char>(ch)))
        {
            cleaned += static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
    }

    if (cleaned.empty())
    {
        throw InvalidStatException("Формула кубиков не может быть пустой.");
    }

    std::size_t dPos = cleaned.find('d');
    if (dPos == std::string::npos)
    {
        return ParseIntStrict(cleaned);
    }

    int count           = (dPos == 0) ? 1 : ParseIntStrict(std::string_view{cleaned}.substr(0, dPos));
    std::size_t modPos  = cleaned.find_first_of("+-", dPos + 1);
    std::size_t sideLen = (modPos == std::string::npos) ? (cleaned.size() - dPos - 1) : (modPos - dPos - 1);
    int sides           = ParseIntStrict(std::string_view{cleaned}.substr(dPos + 1, sideLen));
    int modifier        = (modPos == std::string::npos) ? 0 : ParseIntStrict(std::string_view{cleaned}.substr(modPos));

    return RollDice(count, sides, modifier);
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
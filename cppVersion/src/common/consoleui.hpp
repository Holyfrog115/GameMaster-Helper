#pragma once
#include <algorithm>
#include <string>
#include <string_view>

namespace ui
{
inline constexpr const char* Reset       = "\033[0m";
inline constexpr const char* Bold        = "\033[1m";
inline constexpr const char* Dim         = "\033[2m";
inline constexpr const char* Red         = "\033[31m";
inline constexpr const char* Green       = "\033[32m";
inline constexpr const char* Yellow      = "\033[33m";
inline constexpr const char* Cyan        = "\033[36m";
inline constexpr const char* ClearScreen = "\033[2J\033[H";

// Подсчёт видимых символов в UTF-8 (игнорирует байты продолжения 10xxxxxx)
inline std::size_t Utf8Length(std::string_view text)
{
    std::size_t count = 0;
    for (unsigned char ch : text)
    {
        if ((ch & 0xC0) != 0x80)
        {
            ++count;
        }
    }
    return count;
}

inline std::string PadRight(std::string_view text, std::size_t width)
{
    std::size_t len = Utf8Length(text);
    if (len >= width)
    {
        return std::string{text};
    }
    return std::string{text} + std::string(width - len, ' ');
}

inline std::string PadLeft(std::string_view text, std::size_t width)
{
    std::size_t len = Utf8Length(text);
    if (len >= width)
    {
        return std::string{text};
    }
    return std::string(width - len, ' ') + std::string{text};
}

inline std::string HealthBar(int currentHp, int maxHp, int width = 8)
{
    if (maxHp <= 0)
    {
        maxHp = 1;
    }
    double ratio = std::clamp(static_cast<double>(currentHp) / static_cast<double>(maxHp), 0.0, 1.0);
    int filled   = static_cast<int>(ratio * width + 0.5);
    if (currentHp > 0 && filled == 0)
    {
        filled = 1;
    }

    const char* color = Green;
    if (currentHp <= 0)
    {
        color = Dim;
    }
    else if (ratio <= 0.35)
    {
        color = Red;
    }
    else if (ratio <= 0.65)
    {
        color = Yellow;
    }

    std::string bar = std::string{color} + "[";
    for (int i = 0; i < width; ++i)
    {
        bar += (i < filled) ? "█" : "░";
    }
    bar += "]";
    bar += Reset;
    return bar;
}
} // namespace ui
#pragma once
#include "exceptions.hpp"
#include <compare>
#include <iostream>

class Coins
{
private:
    long long m_copper = 0;

public:
    Coins() = default;

    explicit Coins(long long gold, long long silver = 0, long long copper = 0)
        : m_copper{gold * 100 + silver * 10 + copper}
    {
    }

    Coins& operator+=(Coins other)
    {
        m_copper += other.m_copper;
        return *this;
    }

    Coins& operator-=(Coins other)
    {
        m_copper -= other.m_copper;
        return *this;
    }

    Coins& operator*=(int count)
    {
        m_copper *= count;
        return *this;
    }

    Coins& operator/=(int count)
    {
        if (count == 0)
        {
            throw new InvalidStatException("Деление на 0");
        }
        m_copper /= count;
        return *this;
    }

    friend Coins operator+(Coins left, Coins right)
    {
        left += right;
        return left;
    }

    friend Coins operator-(Coins left, Coins right)
    {
        left -= right;
        return left;
    }

    friend Coins operator/(Coins coins, int count)
    {
        coins /= count;
        return coins;
    }

    friend Coins operator*(int count, Coins coins)
    {
        coins *= count;
        return coins;
    }

    friend Coins operator*(Coins coins, int count)
    {
        return count * coins;
    }

    auto operator<=>(const Coins& other) const = default;

    friend std::ostream& operator<<(std::ostream& out, Coins coins)
    {
        return out << coins.m_copper / 100 << " ЗМ, " << coins.m_copper % 100 / 10 << " СМ, " << coins.m_copper % 10
                   << " ММ";
    }
};
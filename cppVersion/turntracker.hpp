#pragma once
#include "basecreature.hpp"
#include <concepts>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <vector>

template <typename T>
    requires std::derived_from<T, BaseCreature>
class TurnTracker
{
public:
    struct Entry
    {
        std::shared_ptr<T> creature;
        int initiative;
    };

private:
    std::string m_encounterName{};
    std::vector<Entry> m_entries{};
    int m_round{0};
    std::list<std::string> m_combatLog{};
    int m_maxLogSize{5};

public:
    explicit TurnTracker(const std::string& encounterName, int maxLogSize)
        : m_encounterName{encounterName}
        , : m_maxLogSize{maxLogSize > 0 ? maxLogSize : 1}
    {
    }

    const std::string& GetName() const
    {
        return m_encounterName;
    }

    int GetRound() const
    {
        return m_round;
    }

    std::size_t Size() const
    {
        return m_entries.size();
    }

    const std::vector<Entry>& GetEntries() const
    {
        return m_entries;
    }

    void Add(const std::shared_ptr<T>& creature, int initiative)
    {
        if (creature == nullptr)
        {
            return;
        }

        for (const Entry& entry : m_entries)
        {
            if (entry.creature == creature)
            {
                return;
            }
        }

        std::size_t pos = 0;
        while (pos < m_entries.size() && m_entries[pos].initiative >= initiative)
        {
            ++pos;
        }

        m_entries.insert(m_entries.begin() + pos, Entry{creature, initiative});
        LogEvent(creature->GetName() + " вступает в бой (инициатива " + std::to_string(initiative) + ")");
    }

    T& operator[](std::size_t index)
    {
        return *m_entries.at(index).creature;
    }

    void RunRound()
    {
        ++m_round;
        LogEvent("Начался раунд " + std::to_string(m_round));
        std::cout << "--- " << m_encounterName << " | Раунд " << m_round << " ---\n";
        for (const Entry& entry : m_entries)
        {
            std::cout << entry.creature->GetName() << " [Инициатива " << entry.initiative << "] ";
            entry.creature->TakeTurn();
        }
    }

    void RemoveDefeated()
    {
        std::size_t i = 0;

        while (i < m_entries.size())
        {
            if (m_entries[i].creature->IsDefeated())
            {
                LogEvent(m_entries[i].creature->GetName() + " выбывает из боя");
                m_entries.erase(m_entries.begin() + i);
            }
            else
            {
                ++i;
            }
        }
    }

    const std::list<std::string>& GetCombatLog() const
    {
        return m_combatLog;
    }

    void LogEvent(const std::string& message)
    {
        m_combatLog.push_back(message);
        if (m_combatLog.size() > m_maxLogSize)
        {
            m_combatLog.pop_front();
        }
    }

    void PrintCombatLog() const
    {
        std::cout << "Боевой журнал \"" << m_encounterName << "\" (последние " << m_combatLog.size() << "):\n";
        for (const std::string& record : m_combatLog)
        {
            std::cout << "  - " << record << '\n';
        }
    }

    template <typename U>
        requires std::derived_from<U, T>
    void MergeFrom(const TurnTracker<U>& other)
    {
        for (const auto& entry : other.GetEntries())
        {
            Add(entry.creature, entry.initiative);
        }
    }
};
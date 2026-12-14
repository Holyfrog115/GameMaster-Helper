#pragma once
#include "basecreature.hpp"
#include <algorithm>
#include <concepts>
#include <iostream>
#include <list>
#include <memory>
#include <ranges>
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
    std::size_t m_maxLogSize{5};

public:
    explicit TurnTracker(const std::string& encounterName, std::size_t maxLogSize = 5)
        : m_encounterName{encounterName}
        , m_maxLogSize{maxLogSize > 0 ? maxLogSize : 1}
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

        bool alreadyExists =
            std::ranges::any_of(m_entries, [&creature](const Entry& entry) { return entry.creature == creature; });
        if (alreadyExists)
        {
            return;
        }

        auto pos =
            std::ranges::find_if(m_entries, [initiative](const Entry& entry) { return entry.initiative < initiative; });

        m_entries.insert(pos, Entry{creature, initiative});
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
        for (const Entry& entry :
             m_entries | std::views::filter([](const Entry& e) { return e.creature->IsDefeated(); }))
        {
            LogEvent(entry.creature->GetName() + " выбывает из боя");
        }

        std::erase_if(m_entries, [](const Entry& entry) { return entry.creature->IsDefeated(); });
    }

    const std::list<std::string>& GetCombatLog() const
    {
        return m_combatLog;
    }

    void LogEvent(const std::string& message)
    {
        m_combatLog.push_front(message);
        if (m_combatLog.size() > m_maxLogSize)
        {
            m_combatLog.pop_back();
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

    void FindLowestHP() const
    {
        if (!m_entries.empty())
        {
            auto minHpIt =
                std::ranges::min_element(m_entries, [](const Entry& a, const Entry& b)
                                         { return a.creature->GetCurrentHp() < b.creature->GetCurrentHp(); });

            std::cout << "Самое раненое существо: " << minHpIt->creature->GetName() << " ("
                      << minHpIt->creature->GetCurrentHp() << "/" << minHpIt->creature->GetMaxHp() << " HP)\n";
        }
        else
        {
            std::cout << "Трекер ходов пуст\n";
        }
    }

    void FindHighestHP() const
    {
        if (!m_entries.empty())
        {
            auto maxHpIt =
                std::ranges::max_element(m_entries, [](const Entry& a, const Entry& b)
                                         { return a.creature->GetCurrentHp() < b.creature->GetCurrentHp(); });

            std::cout << "Самое живучее существо: " << maxHpIt->creature->GetName() << " ("
                      << maxHpIt->creature->GetCurrentHp() << "/" << maxHpIt->creature->GetMaxHp() << " HP)\n";
        }
        else
        {
            std::cout << "Трекер ходов пуст\n";
        }
    }

    void PrintAliveSummaries() const
    {
        auto isAlive    = [](const Entry& entry) { return !entry.creature->IsDefeated(); };
        auto aliveStats = [](const Entry& entry)
        {
            return entry.creature->GetName() + " [Инициатива " + std::to_string(entry.initiative) + "] (" +
                   std::to_string(entry.creature->GetCurrentHp()) + "/" + std::to_string(entry.creature->GetMaxHp()) +
                   " HP)";
        };

        auto summaries = m_entries | std::views::filter(isAlive) | std::views::transform(aliveStats);

        for (const auto& summary : summaries)
        {
            std::cout << summary << "\n";
        }
    }

    template <typename U>
        requires std::derived_from<U, T>
    void MergeFrom(const TurnTracker<U>& other)
    {
        std::ranges::for_each(other.GetEntries(), [this](const auto& entry) { Add(entry.creature, entry.initiative); });
    }
};
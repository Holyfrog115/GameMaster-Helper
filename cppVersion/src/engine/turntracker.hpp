#pragma once
#include "common/consoleui.hpp"
#include "common/exceptions.hpp"
#include "model/basecreature.hpp"
#include <algorithm>
#include <concepts>
#include <list>
#include <memory>
#include <ranges>
#include <sstream>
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
    int m_currentTurnIndex{0};
    bool m_isActive{false};
    std::list<std::string> m_combatLog{};
    std::size_t m_maxLogSize{30};

public:
    explicit TurnTracker(const std::string& encounterName = "Боевое столкновение", std::size_t maxLogSize = 30)
        : m_encounterName{encounterName}
        , m_maxLogSize{maxLogSize > 0 ? maxLogSize : 1}
    {
    }

    const std::string& GetName() const
    {
        return m_encounterName;
    }

    void SetName(std::string encounterName)
    {
        m_encounterName = std::move(encounterName);
    }

    int GetRound() const
    {
        return m_round;
    }

    bool IsActive() const
    {
        return m_isActive;
    }

    std::size_t Size() const
    {
        return m_entries.size();
    }

    bool IsEmpty() const
    {
        return m_entries.empty();
    }

    const std::vector<Entry>& GetEntries() const
    {
        return m_entries;
    }

    void Clear()
    {
        m_entries.clear();
        m_combatLog.clear();
        m_round            = 0;
        m_currentTurnIndex = 0;
        m_isActive         = false;
    }

    void Add(const std::shared_ptr<T>& creature, int initiative)
    {
        if (creature == nullptr)
        {
            return;
        }

        auto existingIt =
            std::ranges::find_if(m_entries, [&creature](const Entry& entry) { return entry.creature == creature; });
        if (existingIt != m_entries.end())
        {
            if (m_isActive)
            {
                throw GameRuleException("Нельзя изменять инициативу участника \"" + creature->GetName() +
                                        "\" после начала боя.");
            }
            return;
        }

        auto pos =
            std::ranges::find_if(m_entries, [initiative](const Entry& entry) { return entry.initiative < initiative; });
        std::ptrdiff_t insertIndex = std::distance(m_entries.begin(), pos);

        m_entries.insert(pos, Entry{creature, initiative});

        if (m_isActive && insertIndex <= m_currentTurnIndex)
        {
            ++m_currentTurnIndex;
        }

        LogEvent(creature->GetName() + " вступает в бой (инициатива " + std::to_string(initiative) + ")");
    }

    T& operator[](std::size_t index)
    {
        return *m_entries.at(index).creature;
    }

    std::shared_ptr<T> FindByName(const std::string& name) const
    {
        auto it = std::ranges::find_if(m_entries, [&name](const Entry& entry)
                                       { return entry.creature != nullptr && entry.creature->GetName() == name; });
        return (it != m_entries.end()) ? it->creature : nullptr;
    }

    void StartCombat()
    {
        if (m_entries.empty())
        {
            throw GameRuleException("Невозможно начать бой: в трекере ходов нет участников.");
        }

        m_isActive         = true;
        m_round            = 1;
        m_currentTurnIndex = 0;
        LogEvent("Бой \"" + m_encounterName + "\" начался. Раунд 1.");
    }

    std::shared_ptr<T> GetCurrentActor() const
    {
        if (!m_isActive || m_entries.empty() || m_currentTurnIndex < 0 ||
            static_cast<std::size_t>(m_currentTurnIndex) >= m_entries.size())
        {
            return nullptr;
        }
        return m_entries[static_cast<std::size_t>(m_currentTurnIndex)].creature;
    }

    int GetCurrentInitiative() const
    {
        if (!m_isActive || m_entries.empty() || m_currentTurnIndex < 0 ||
            static_cast<std::size_t>(m_currentTurnIndex) >= m_entries.size())
        {
            return 0;
        }
        return m_entries[static_cast<std::size_t>(m_currentTurnIndex)].initiative;
    }

    void RemoveDefeated()
    {
        std::size_t i = 0;
        while (i < m_entries.size())
        {
            if (m_entries[i].creature == nullptr || m_entries[i].creature->IsDefeated())
            {
                if (m_entries[i].creature != nullptr)
                {
                    LogEvent(m_entries[i].creature->GetName() + " выбывает из боя");
                }
                m_entries.erase(m_entries.begin() + i);
                if (i <= m_currentTurnIndex)
                {
                    --m_currentTurnIndex;
                }
            }
            else
            {
                ++i;
            }
        }
    }

    std::string NextTurn()
    {
        if (!m_isActive)
        {
            throw GameRuleException("Бой ещё не начат или уже завершён.");
        }

        if (auto finishingActor = GetCurrentActor(); finishingActor != nullptr)
        {
            finishingActor->RemoveExpiredConditions();
        }

        RemoveDefeated();

        if (m_entries.empty())
        {
            m_isActive = false;
            LogEvent("Бой завершён: в трекере не осталось участников.");
            return "В трекере не осталось активных участников.";
        }

        ++m_currentTurnIndex;
        if (m_currentTurnIndex >= m_entries.size())
        {
            m_currentTurnIndex = 0;
            ++m_round;
            LogEvent("Начался раунд " + std::to_string(m_round));
        }

        auto nextActor = GetCurrentActor();
        std::ostringstream oss;
        oss << "Раунд " << m_round << " | Ход: " << nextActor->GetName() << " [Инициатива " << GetCurrentInitiative()
            << "]";
        if (!nextActor->CanAct())
        {
            oss << " (не может действовать в текущем состоянии)";
        }

        LogEvent(oss.str());
        return oss.str();
    }

    void EndCombat()
    {
        if (m_isActive)
        {
            m_isActive = false;
            LogEvent("Бой \"" + m_encounterName + "\" завершён.");
        }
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

    std::string FormatCombatLog() const
    {
        std::ostringstream oss;
        oss << "Боевой журнал \"" << m_encounterName << "\" (записей: " << m_combatLog.size() << "):\n";
        for (const std::string& record : m_combatLog)
        {
            oss << "  - " << record << '\n';
        }
        return oss.str();
    }

    std::shared_ptr<T> FindLowestHP() const
    {
        if (m_entries.empty())
        {
            return nullptr;
        }
        auto minHpIt = std::ranges::min_element(m_entries, [](const Entry& a, const Entry& b)
                                                { return a.creature->GetCurrentHp() < b.creature->GetCurrentHp(); });
        return minHpIt->creature;
    }

    std::shared_ptr<T> FindHighestHP() const
    {
        if (m_entries.empty())
        {
            return nullptr;
        }
        auto maxHpIt = std::ranges::max_element(m_entries, [](const Entry& a, const Entry& b)
                                                { return a.creature->GetCurrentHp() < b.creature->GetCurrentHp(); });
        return maxHpIt->creature;
    }

    std::vector<std::string> GetAliveSummaries() const
    {
        auto isAlive    = [](const Entry& entry) { return !entry.creature->IsDefeated(); };
        auto aliveStats = [](const Entry& entry)
        {
            return entry.creature->GetName() + " [Инициатива " + std::to_string(entry.initiative) + "] (" +
                   std::to_string(entry.creature->GetCurrentHp()) + "/" + std::to_string(entry.creature->GetMaxHp()) +
                   " HP)";
        };

        std::vector<std::string> result;
        for (const auto& summary : m_entries | std::views::filter(isAlive) | std::views::transform(aliveStats))
        {
            result.push_back(summary);
        }
        return result;
    }

    std::string FormatQueue() const
    {
        std::ostringstream oss;
        oss << ui::Bold << ui::Cyan << "=== " << m_encounterName << " | Раунд " << m_round << " ===" << ui::Reset
            << "\n";
        oss << ui::Dim << "   #  Иниц  " << ui::PadRight("Имя", 22) << "  КЗ   Здоровье" << ui::Reset << "\n";

        for (std::size_t i = 0; i < m_entries.size(); ++i)
        {
            const auto& entry = m_entries[i];
            const auto& c     = entry.creature;
            bool current      = m_isActive && (static_cast<int>(i) == m_currentTurnIndex);

            oss << (current ? (std::string{ui::Yellow} + ui::Bold + "-> ") : "   ");
            oss << ui::PadLeft(std::to_string(i + 1), 2) << "  ";
            oss << ui::PadLeft(std::to_string(entry.initiative), 4) << "  ";
            oss << ui::PadRight(c->GetName(), 22) << "  ";
            oss << ui::PadLeft(std::to_string(c->GetArmorClass()), 2) << "   ";
            if (current)
            {
                oss << ui::Reset;
            }

            oss << ui::HealthBar(c->GetCurrentHp(), c->GetMaxHp()) << " " << c->GetCurrentHp() << "/" << c->GetMaxHp();

            if (c->IsDefeated())
            {
                oss << " " << ui::Red << "[Мёртв]" << ui::Reset;
            }
            else if (c->GetCurrentHp() == 0)
            {
                oss << " " << ui::Yellow << "[Без сознания]" << ui::Reset;
            }

            if (!c->GetConditions().empty())
            {
                oss << " " << ui::Yellow;
                for (const auto& cond : c->GetConditions())
                {
                    oss << "[" << cond.Describe() << "] ";
                }
                oss << ui::Reset;
            }

            oss << "\n";
        }
        return oss.str();
    }

    template <typename U>
        requires std::derived_from<U, T>
    void MergeFrom(const TurnTracker<U>& other)
    {
        std::ranges::for_each(other.GetEntries(), [this](const auto& entry) { Add(entry.creature, entry.initiative); });
    }
};
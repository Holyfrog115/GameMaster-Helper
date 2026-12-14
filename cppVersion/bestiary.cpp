#include "bestiary.hpp"
#include "basecreature.hpp"
#include "exceptions.hpp"
#include <iostream>
#include <map>
#include <memory>
#include <string>

void Bestiary::Register(const std::string& key, std::unique_ptr<BaseCreature> prototype)
{
    if (prototype == nullptr)
    {
        throw InvalidStatException("Шаблон существа не может быть пустым.");
    }
    m_templates[key] = std::move(prototype);
}

bool Bestiary::Contains(const std::string& key) const
{
    return m_templates.contains(key);
}

std::size_t Bestiary::Size() const
{
    return m_templates.size();
}

std::unique_ptr<BaseCreature> Bestiary::Spawn(const std::string& key) const
{
    auto it = m_templates.find(key);
    if (it == m_templates.end())
    {
        throw GameRuleException("Шаблон существа \"" + key + "\" не найден в бестиарии.");
    }
    return it->second->Clone();
}

std::unique_ptr<BaseCreature> Bestiary::Spawn(const std::string& key, const std::string& customName) const
{
    std::unique_ptr<BaseCreature> creature = Spawn(key);
    creature->SetName(customName);
    return creature;
}

void Bestiary::Remove(const std::string& key)
{
    m_templates.erase(key);
}

void Bestiary::PrintCatalog() const
{
    std::cout << "Бестиарий (всего " << m_templates.size() << "):\n";
    for (const auto& [key, prototype] : m_templates)
    {
        std::cout << "  [" << key << "] -> " << *prototype << '\n';
    }
}
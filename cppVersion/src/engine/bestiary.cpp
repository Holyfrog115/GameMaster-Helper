#include "engine/bestiary.hpp"
#include "common/exceptions.hpp"
#include "model/basecreature.hpp"
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

void Bestiary::Register(const std::string& key, std::unique_ptr<BaseCreature> prototype)
{
    if (key.empty())
    {
        throw InvalidStatException("Ключ шаблона существа не может быть пустым.");
    }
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

std::vector<std::string> Bestiary::GetKeys() const
{
    std::vector<std::string> keys;
    keys.reserve(m_templates.size());
    for (const auto& [key, _] : m_templates)
    {
        keys.push_back(key);
    }
    return keys;
}

const BaseCreature* Bestiary::FindTemplate(const std::string& key) const
{
    auto it = m_templates.find(key);
    return (it != m_templates.end()) ? it->second.get() : nullptr;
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

std::string Bestiary::FormatCatalog() const
{
    std::ostringstream oss;
    oss << "Бестиарий (всего " << m_templates.size() << "):\n";
    for (const auto& [key, prototype] : m_templates)
    {
        oss << "  [" << key << "] -> " << *prototype << '\n';
    }
    return oss.str();
}

void Bestiary::PrintCatalog() const
{
    std::cout << FormatCatalog();
}
#pragma once
#include "model/basecreature.hpp"
#include <map>
#include <memory>
#include <string>
#include <vector>

class Bestiary
{
private:
    std::map<std::string, std::unique_ptr<BaseCreature>> m_templates;

public:
    void Register(const std::string& key, std::unique_ptr<BaseCreature> prototype);
    bool Contains(const std::string& key) const;
    std::size_t Size() const;
    std::vector<std::string> GetKeys() const;
    const BaseCreature* FindTemplate(const std::string& key) const;
    std::unique_ptr<BaseCreature> Spawn(const std::string& key) const;
    std::unique_ptr<BaseCreature> Spawn(const std::string& key, const std::string& customName) const;
    void Remove(const std::string& key);
    std::string FormatCatalog() const;
    void PrintCatalog() const;
};
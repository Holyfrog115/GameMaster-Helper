#pragma once
#include "common/exceptions.hpp"
#include "common/utility.hpp"
#include <string>

enum class DamageType
{
    Bludgeoning, // Дробящий
    Piercing,    // Колющий
    Slashing,    // Рубящий
    Fire,        // Огонь
    Cold,        // Холод
    Poison,      // Яд
    Acid,        // Кислота
    Lightning,   // Электричество
    Thunder,     // Звук
    Radiant,     // Излучение
    Necrotic,    // Некротический
    Psychic,     // Психический
    Force        // Силовой
};

inline std::string DamageTypeToString(DamageType type)
{
    switch (type)
    {
    case DamageType::Bludgeoning:
        return "Дробящий";
    case DamageType::Piercing:
        return "Колющий";
    case DamageType::Slashing:
        return "Рубящий";
    case DamageType::Fire:
        return "Огонь";
    case DamageType::Cold:
        return "Холод";
    case DamageType::Poison:
        return "Яд";
    case DamageType::Acid:
        return "Кислота";
    case DamageType::Lightning:
        return "Электричество";
    case DamageType::Thunder:
        return "Звук";
    case DamageType::Radiant:
        return "Излучение";
    case DamageType::Necrotic:
        return "Некротический";
    case DamageType::Psychic:
        return "Психический";
    case DamageType::Force:
        return "Силовой";
    }
    return "Неизвестный";
}

inline DamageType ParseDamageType(const std::string& raw)
{
    std::string key = LowerString(raw);
    if (key == "bludgeoning" || key == "дробящий")
        return DamageType::Bludgeoning;
    if (key == "piercing" || key == "колющий")
        return DamageType::Piercing;
    if (key == "slashing" || key == "рубящий")
        return DamageType::Slashing;
    if (key == "fire" || key == "огонь")
        return DamageType::Fire;
    if (key == "cold" || key == "холод")
        return DamageType::Cold;
    if (key == "poison" || key == "яд")
        return DamageType::Poison;
    if (key == "acid" || key == "кислота")
        return DamageType::Acid;
    if (key == "lightning" || key == "электричество")
        return DamageType::Lightning;
    if (key == "thunder" || key == "звук")
        return DamageType::Thunder;
    if (key == "radiant" || key == "излучение")
        return DamageType::Radiant;
    if (key == "necrotic" || key == "некротический")
        return DamageType::Necrotic;
    if (key == "psychic" || key == "психический")
        return DamageType::Psychic;
    if (key == "force" || key == "силовой")
        return DamageType::Force;

    throw InvalidStatException("Неизвестный тип урона: \"" + raw + "\".");
}
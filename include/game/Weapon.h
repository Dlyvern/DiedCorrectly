#pragma once

#include <string>
#include <vector>

#include "game/Effect.h"

namespace dc {

struct WeaponEffect {
    EffectType type;
    int damage_per_turn;
    int duration_turns;
};

struct CraftingMaterials {
    int scrap = 0;
    int blade = 0;
    int tape = 0;
    int wire = 0;
    int poison_berries = 0;
    int cooling_radiator = 0;
    int flint = 0;
};

class Weapon {
 public:
    Weapon(std::string name, int base_damage, int requires_strength);

    const std::string& name() const;
    int baseDamage() const;
    int requiresStrength() const;
    int level() const;
    int slotsRemaining() const;

    bool hasEffect(EffectType type) const;
    const std::vector<WeaponEffect>& effects() const;

    bool tryAddEffect(EffectType type, CraftingMaterials& mats);
    void upgrade(int& rocks_available);

    static CraftingMaterials effectCost(EffectType type);
    int rocksRequiredForUpgrade() const;

 private:
    std::string m_name;
    int m_base_damage;
    int m_requires_strength;
    int m_level = 1;
    int m_slots_remaining = 2;
    int m_upgrade_strength = 2;
    int m_requires_rocks = 2;
    std::vector<WeaponEffect> m_effects;
};

}  // namespace dc

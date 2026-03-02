#include "game/Weapon.h"

namespace dc {

Weapon::Weapon(std::string name, int base_damage, int requires_strength)
    : m_name(std::move(name)),
      m_base_damage(base_damage),
      m_requires_strength(requires_strength) {}

const std::string& Weapon::name() const { return m_name; }
int Weapon::baseDamage() const { return m_base_damage; }
int Weapon::requiresStrength() const { return m_requires_strength; }
int Weapon::level() const { return m_level; }
int Weapon::slotsRemaining() const { return m_slots_remaining; }
int Weapon::rocksRequiredForUpgrade() const { return m_requires_rocks; }

bool Weapon::hasEffect(EffectType type) const {
    for (const auto& e : m_effects) {
        if (e.type == type) return true;
    }
    return false;
}

const std::vector<WeaponEffect>& Weapon::effects() const { return m_effects; }

CraftingMaterials Weapon::effectCost(EffectType type) {
    switch (type) {
        case EffectType::Poison:      return {.scrap = 3, .tape = 2, .poison_berries = 1};
        case EffectType::Electricity: return {.scrap = 2, .tape = 4, .wire = 3};
        case EffectType::Fire:        return {.scrap = 3, .tape = 1, .flint = 1};
        case EffectType::Bleeding:    return {.scrap = 4, .blade = 2, .tape = 3};
        case EffectType::Frost:       return {.scrap = 3, .tape = 3, .cooling_radiator = 1};
    }
    return {};
}

bool Weapon::tryAddEffect(EffectType type, CraftingMaterials& mats) {
    if (m_slots_remaining <= 0 || hasEffect(type)) return false;
    const auto cost = effectCost(type);
    if (mats.scrap < cost.scrap || mats.blade < cost.blade ||
        mats.tape < cost.tape || mats.wire < cost.wire ||
        mats.poison_berries < cost.poison_berries ||
        mats.cooling_radiator < cost.cooling_radiator ||
        mats.flint < cost.flint) {
        return false;
    }
    mats.scrap -= cost.scrap;
    mats.blade -= cost.blade;
    mats.tape -= cost.tape;
    mats.wire -= cost.wire;
    mats.poison_berries -= cost.poison_berries;
    mats.cooling_radiator -= cost.cooling_radiator;
    mats.flint -= cost.flint;

    int dmg = 0, dur = 0;
    switch (type) {
        case EffectType::Fire:        dmg = 4; dur = 5;  break;
        case EffectType::Frost:       dmg = 2; dur = 6;  break;
        case EffectType::Poison:      dmg = 2; dur = 10; break;
        case EffectType::Bleeding:    dmg = 3; dur = 3;  break;
        case EffectType::Electricity: dmg = 2; dur = 3;  break;
    }
    m_effects.push_back({type, dmg, dur});
    --m_slots_remaining;
    return true;
}

void Weapon::upgrade(int& rocks_available) {
    if (rocks_available < m_requires_rocks) return;
    rocks_available -= m_requires_rocks;
    m_base_damage += m_upgrade_strength;
    m_requires_rocks += 3;
    m_upgrade_strength += 2;
    ++m_level;
}

}  // namespace dc

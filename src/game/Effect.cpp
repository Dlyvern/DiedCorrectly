#include "game/Effect.h"

#include <algorithm>

namespace dc {

std::string StatusEffect::typeName() const {
    switch (type) {
        case EffectType::Fire:        return "Fire";
        case EffectType::Frost:       return "Frost";
        case EffectType::Poison:      return "Poison";
        case EffectType::Bleeding:    return "Bleeding";
        case EffectType::Electricity: return "Elec";
    }
    return "?";
}

void EffectHolder::applyEffect(StatusEffect effect) {
    for (auto& e : m_effects) {
        if (e.type == effect.type) {
            e.turns_remaining = std::max(e.turns_remaining, effect.turns_remaining);
            return;
        }
    }
    m_effects.push_back(effect);
}

void EffectHolder::tickEffects(int& damage_out, std::string& log_out) {
    damage_out = 0;
    log_out.clear();
    for (auto& e : m_effects) {
        if (e.turns_remaining > 0) {
            damage_out += e.damage_per_turn;
            log_out += e.typeName() + "(−" + std::to_string(e.damage_per_turn) + ") ";
            --e.turns_remaining;
        }
    }
    m_effects.erase(
        std::remove_if(m_effects.begin(), m_effects.end(),
                       [](const StatusEffect& e) { return e.turns_remaining <= 0; }),
        m_effects.end());
}

bool EffectHolder::hasEffect(EffectType type) const {
    for (const auto& e : m_effects) {
        if (e.type == type) return true;
    }
    return false;
}

void EffectHolder::removeEffect(EffectType type) {
    m_effects.erase(
        std::remove_if(m_effects.begin(), m_effects.end(),
                       [type](const StatusEffect& e) { return e.type == type; }),
        m_effects.end());
}

const std::vector<StatusEffect>& EffectHolder::activeEffects() const { return m_effects; }

void EffectHolder::clear() { m_effects.clear(); }

}  // namespace dc

#pragma once

#include <string>
#include <vector>

namespace dc {

enum class EffectType { Fire, Frost, Poison, Bleeding, Electricity };

struct StatusEffect {
    EffectType type;
    int damage_per_turn = 0;
    int turns_remaining = 0;

    std::string typeName() const;
};

class EffectHolder {
 public:
    void applyEffect(StatusEffect effect);
    void tickEffects(int& damage_out, std::string& log_out);
    bool hasEffect(EffectType type) const;
    void removeEffect(EffectType type);
    const std::vector<StatusEffect>& activeEffects() const;
    void clear();

 private:
    std::vector<StatusEffect> m_effects;
};

}  // namespace dc

#pragma once

#include <string>

namespace dc {

enum class ArmorSlot { Head, Torso, Legs, Shoes };

class ArmorPiece {
 public:
    ArmorPiece(std::string name, ArmorSlot slot, float resistance, float thorns, float dodge);

    const std::string& name() const;
    ArmorSlot slot() const;
    float resistance() const;
    float thorns() const;
    float dodge() const;

 private:
    std::string m_name;
    ArmorSlot m_slot;
    float m_resistance;
    float m_thorns;
    float m_dodge;
};

}  // namespace dc

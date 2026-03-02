#include "game/Armor.h"

namespace dc {

ArmorPiece::ArmorPiece(std::string name, ArmorSlot slot, float resistance,
                       float thorns, float dodge)
    : m_name(std::move(name)),
      m_slot(slot),
      m_resistance(resistance),
      m_thorns(thorns),
      m_dodge(dodge) {}

const std::string& ArmorPiece::name() const { return m_name; }
ArmorSlot ArmorPiece::slot() const { return m_slot; }
float ArmorPiece::resistance() const { return m_resistance; }
float ArmorPiece::thorns() const { return m_thorns; }
float ArmorPiece::dodge() const { return m_dodge; }

}  // namespace dc

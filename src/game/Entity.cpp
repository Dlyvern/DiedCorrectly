#include "game/Entity.h"

#include <algorithm>

namespace dc {

Entity::Entity(std::string name, Stats stats, std::vector<std::string> sprite)
    : m_name(std::move(name)), m_stats(stats), m_sprite(std::move(sprite)) {}

const std::string& Entity::name() const { return m_name; }

const Stats& Entity::stats() const { return m_stats; }

Stats& Entity::mutableStats() { return m_stats; }

const std::vector<std::string>& Entity::sprite() const { return m_sprite; }

bool Entity::isAlive() const { return m_stats.hp > 0; }

int Entity::rollAttackDamage(std::mt19937& rng) const {
  std::uniform_int_distribution<int> base_roll(-1, 3);
  const int base = std::max(1, m_stats.base_damage + base_roll(rng));

  std::uniform_int_distribution<int> chance(1, 100);
  const int crit_threshold = std::min(40, std::max(0, m_stats.luck * 3));
  const bool crit = chance(rng) <= crit_threshold;

  return crit ? base * 2 : base;
}

void Entity::takeDamage(int raw_damage) {
  const int mitigated_damage = std::max(1, raw_damage - m_stats.armor);
  m_stats.hp = std::max(0, m_stats.hp - mitigated_damage);
}

}  // namespace dc

#pragma once

#include <random>
#include <string>
#include <vector>

namespace dc {

struct Stats {
    int hp = 0;
    int max_hp = 0;
    int mana = 0;
    int max_mana = 0;
    int armor = 0;
    int base_damage = 0;
    int luck = 0;
    int strength = 0;
};

class Entity {
 public:
    Entity(std::string name, Stats stats, std::vector<std::string> sprite);
    virtual ~Entity() = default;

    const std::string& name() const;
    const Stats& stats() const;
    Stats& mutableStats();
    const std::vector<std::string>& sprite() const;

    bool isAlive() const;
    virtual int rollAttackDamage(std::mt19937& rng) const;
    void takeDamage(int raw_damage);

 protected:
    std::string m_name;
    Stats m_stats;
    std::vector<std::string> m_sprite;
};

}  // namespace dc

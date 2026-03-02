#include "game/Enemy.h"

#include <algorithm>

#include "game/Player.h"

namespace dc {

Enemy::Enemy(std::string name, Stats stats, std::vector<std::string> sprite,
             EnemyType type, int exp_reward, int gold_reward)
    : Entity(std::move(name), stats, std::move(sprite)),
      m_type(type),
      m_exp_reward(exp_reward),
      m_gold_reward(gold_reward) {}

EnemyType Enemy::type() const { return m_type; }
int Enemy::expReward() const { return m_exp_reward; }
int Enemy::goldReward() const { return m_gold_reward; }
EffectHolder& Enemy::effects() { return m_effects; }
const EffectHolder& Enemy::effects() const { return m_effects; }

int Enemy::rollAttackDamage(std::mt19937& rng) const {
    std::uniform_int_distribution<int> roll(-1, 2);
    return std::max(1, m_stats.base_damage + roll(rng));
}

std::unique_ptr<Enemy> Enemy::create(EnemyType type, int stage) {
    switch (type) {
        case EnemyType::Rat:     return std::make_unique<RatEnemy>(stage);
        case EnemyType::Org:     return std::make_unique<OrgEnemy>(stage);
        case EnemyType::Goblin:  return std::make_unique<GoblinEnemy>(stage);
        case EnemyType::RatBoss: return std::make_unique<RatBossEnemy>(stage);
    }
    return nullptr;
}

RatEnemy::RatEnemy(int stage)
    : Enemy(
          "Rat",
          Stats{
              .hp = 60 + stage * 5,
              .max_hp = 60 + stage * 5,
              .armor = 0 + stage * 2,
              .base_damage = 8 + stage * 3,
              .luck = 2,
          },
          {
              "....######....",
              "...########...",
              "..##..@@..##..",
              ".##########.##",
              "..##########..",
              "...##....##...",
              "....##..##....",
          },
          EnemyType::Rat, 3, 20) {}

bool RatEnemy::trySpecialAttack(std::mt19937& rng, Player& player,
                                   std::string& log) {
    std::uniform_int_distribution<int> roll(1, 100);
    if (roll(rng) > 20) return false;
    auto& p = player.mutableStats();
    p.hp = std::max(0, p.hp - 6);
    p.armor = std::max(0, p.armor - 1);
    log = "Rat used Frost Bite! (−6 HP, −1 Armor this battle)";
    return true;
}

OrgEnemy::OrgEnemy(int stage)
    : Enemy(
          "Org",
          Stats{
              .hp = 110 + stage * 5,
              .max_hp = 110 + stage * 5,
              .armor = 4 + stage * 2,
              .base_damage = 14 + stage * 3,
              .luck = 1,
              .strength = 5,
          },
          {
              "...########...",
              "..##########..",
              ".####..@@..####",
              ".##############",
              "..##########..",
              "..###.##.###..",
              "...##....##...",
          },
          EnemyType::Org, 6, 100) {}

bool OrgEnemy::trySpecialAttack(std::mt19937& rng, Player& player,
                                   std::string& log) {
    std::uniform_int_distribution<int> roll(1, 100);
    if (roll(rng) > 18) return false;
    const int bonus = m_stats.base_damage / 2;
    player.mutableStats().hp = std::max(0, player.mutableStats().hp - bonus);
    log = "Org unleashed Heavy Strike! (−" + std::to_string(bonus) + " HP)";
    return true;
}

GoblinEnemy::GoblinEnemy(int stage)
    : Enemy(
          "Goblin",
          Stats{
              .hp = 50 + stage * 5,
              .max_hp = 50 + stage * 5,
              .armor = 1 + stage * 2,
              .base_damage = 10 + stage * 3,
              .luck = 4,
          },
          {
              "....######....",
              "...########...",
              "..##.@@.@.##..",
              "..##########..",
              "...########...",
              "....##..##....",
              "...####..####.",
          },
          EnemyType::Goblin, 2, 60) {}

bool GoblinEnemy::trySpecialAttack(std::mt19937& rng, Player& player,
                                      std::string& log) {
    std::uniform_int_distribution<int> roll(1, 100);
    if (roll(rng) > 22) return false;
    player.effects().applyEffect({EffectType::Poison, 2, 4});
    log = "Goblin threw poison! (Poisoned for 4 turns)";
    return true;
}

RatBossEnemy::RatBossEnemy(int stage)
    : Enemy(
          "King Rat",
          Stats{
              .hp = 150 + stage * 5,
              .max_hp = 150 + stage * 5,
              .armor = 12 + stage * 2,
              .base_damage = 10 + stage * 3,
              .luck = 3,
          },
          {
              ".#...#...#.....",
              ".###########...",
              "..###########..",
              "..##..@@..##...",
              "..###########..",
              "...#########...",
              "....#######....",
          },
          EnemyType::RatBoss, 10, 300) {}

bool RatBossEnemy::trySpecialAttack(std::mt19937& rng, Player& player,
                                       std::string& log) {
    std::uniform_int_distribution<int> roll(1, 100);
    const int r = roll(rng);
    if (r <= 15) {
        auto& p = player.mutableStats();
        p.hp = std::max(0, p.hp - 12);
        p.armor = std::max(0, p.armor - 2);
        log = "King Rat used Royal Frost Bite! (−12 HP, −2 Armor)";
        return true;
    }
    if (r <= 30) {
        player.effects().applyEffect({EffectType::Bleeding, 3, 4});
        log = "King Rat slashed you! (Bleeding for 4 turns)";
        return true;
    }
    return false;
}

}  // namespace dc

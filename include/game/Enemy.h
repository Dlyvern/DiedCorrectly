#pragma once

#include <memory>
#include <random>

#include "game/Effect.h"
#include "game/Entity.h"

namespace dc {

class Player;

enum class EnemyType { Rat, Org, Goblin, RatBoss };

class Enemy : public Entity {
 public:
    Enemy(std::string name, Stats stats, std::vector<std::string> sprite,
          EnemyType type, int exp_reward, int gold_reward);
    ~Enemy() override = default;

    EnemyType type() const;
    int expReward() const;
    int goldReward() const;
    EffectHolder& effects();
    const EffectHolder& effects() const;

    virtual bool trySpecialAttack(std::mt19937& rng, Player& player,
                                    std::string& log) = 0;
    int rollAttackDamage(std::mt19937& rng) const override;

    static std::unique_ptr<Enemy> create(EnemyType type, int stage);

 protected:
    EnemyType m_type;
    int m_exp_reward;
    int m_gold_reward;
    EffectHolder m_effects;
};

class RatEnemy final : public Enemy {
 public:
    explicit RatEnemy(int stage);
    bool trySpecialAttack(std::mt19937& rng, Player& player, std::string& log) override;
};

class OrgEnemy final : public Enemy {
 public:
    explicit OrgEnemy(int stage);
    bool trySpecialAttack(std::mt19937& rng, Player& player, std::string& log) override;
};

class GoblinEnemy final : public Enemy {
 public:
    explicit GoblinEnemy(int stage);
    bool trySpecialAttack(std::mt19937& rng, Player& player, std::string& log) override;
};

class RatBossEnemy final : public Enemy {
 public:
    explicit RatBossEnemy(int stage);
    bool trySpecialAttack(std::mt19937& rng, Player& player, std::string& log) override;
};

}  // namespace dc

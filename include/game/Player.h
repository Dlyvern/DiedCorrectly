#pragma once

#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "game/Armor.h"
#include "game/Effect.h"
#include "game/Entity.h"
#include "game/Weapon.h"

namespace dc {

struct PlayerInventory {
    int heal_potions = 2;
    int mana_potions = 2;
    int heal_potion_power = 10;
    int mana_potion_power = 10;
    int flame_potions = 0;
    int frost_potions = 0;
    int poison_potions = 0;
    int strength_potions = 0;
    int experience_potions = 0;
    int golds = 100;
    int meat = 1;
    int fuel = 5;
    int rock_upgrades = 0;
    int keys = 0;
    int scrap = 0;
    int blade = 0;
    int tape = 0;
    int wire = 0;
    int poison_berries = 0;
    int cooling_radiator = 0;
    int flint = 0;
    int skin_rat = 0;
};

struct PlayerSkills {
    int points = 1;
    int medicine = 1;
    int master_of_weapons = 1;
    int damage_resistance = 1;
    int science = 1;
    int deep_pockets = 1;
    int lucky_skill = 1;
    int mana_sharpness = 1;
    int invisibility_skill = 1;
};

struct PlayerNeeds {
    float hunger = 100.0f;
    float thirsty = 100.0f;
    float sleep_val = 100.0f;
};

struct PlayerFlags {
    bool hard_mode = false;
    bool find_alchemy_table = false;
    bool find_wizard = false;
    bool saved_guy = false;
    bool side_quest_skin_rat = false;
    bool side_quest_skin_rat_declined = false;
    bool tutorial_bonfire_done = false;
    bool rat_boss_next = false;
    int killed_enemies = 0;
    int stage_threshold = 5;
    int current_stage = 0;
};

class Player final : public Entity {
 public:
    Player();

    void reset();

    PlayerInventory& inventory();
    const PlayerInventory& inventory() const;
    PlayerSkills& skills();
    const PlayerSkills& skills() const;
    PlayerNeeds& needs();
    const PlayerNeeds& needs() const;
    PlayerFlags& flags();
    const PlayerFlags& flags() const;
    EffectHolder& effects();
    const EffectHolder& effects() const;

    int level() const;
    int experience() const;
    void addExperience(int amount, std::string& log);

    const std::vector<Weapon>& weapons() const;
    std::vector<Weapon>& mutableWeapons();
    Weapon* equippedWeapon();
    const Weapon* equippedWeapon() const;
    bool equipWeapon(std::size_t idx);
    void addWeapon(Weapon w);
    std::size_t equippedWeaponIndex() const;

    const std::vector<ArmorPiece>& armorPieces() const;
    std::vector<ArmorPiece>& mutableArmorPieces();
    void addArmorPiece(ArmorPiece p);
    bool equipArmor(ArmorSlot slot, std::size_t idx);
    const ArmorPiece* equippedArmor(ArmorSlot slot) const;
    float totalResistance() const;
    float totalThorns() const;
    float totalDodge() const;

    bool hasShield() const;
    void giveShield();
    int shieldResistance() const;
    int parryChance() const;

    bool learnedSharpWeapon() const;
    bool learnedInvisibility() const;
    void learnSharpWeapon();
    void learnInvisibility();
    int powerOfSharpness() const;
    int powerOfInvisibility() const;

    bool useHealPotion(std::string& msg);
    bool useManaPotion(std::string& msg);
    bool castSharpWeapon(std::string& msg);
    int consumeSharpnessBonus();
    bool castInvisibility(std::string& msg);
    int consumeInvisibilityTurn();

    int rollAttackDamage(std::mt19937& rng) const override;

    int shotgunShellsReload() const;
    int shotgunShellsCarry() const;
    int shotgunDamage() const;
    bool shoot(std::string& msg);
    bool reloadShotgun(std::string& msg);

 private:
    int m_level = 1;
    int m_experience = 0;
    int m_sharpness_turns = 0;
    bool m_learned_sharp = false;
    bool m_learned_invis = false;
    int m_invis_turns = 0;
    int m_shotgun_reload = 2;
    int m_shotgun_carry = 1;
    int m_shotgun_carry_max = 4;
    int m_shotgun_damage = 10;
    bool m_has_shield = false;

    PlayerInventory m_inventory;
    PlayerSkills m_skills;
    PlayerNeeds m_needs;
    PlayerFlags m_flags;
    EffectHolder m_effects;

    std::vector<Weapon> m_weapons;
    std::size_t m_equipped_weapon = 0;
    std::vector<ArmorPiece> m_armor_pieces;
    std::unordered_map<int, std::size_t> m_equipped_armor;
};

}  // namespace dc

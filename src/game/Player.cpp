#include "game/Player.h"

#include <algorithm>

namespace dc {

namespace {

Stats makePlayerStats() {
    return {
        .hp = 100,
        .max_hp = 100,
        .mana = 20,
        .max_mana = 20,
        .armor = 0,
        .base_damage = 0,
        .luck = 3,
        .strength = 0,
    };
}

std::vector<std::string> makePlayerSprite() {
    return {
        "....####....",
        "...######...",
        "..##@..@##..",
        "..########..",
        "...######...",
        "....#..#....",
        "...##..##...",
    };
}

}  // namespace

Player::Player()
    : Entity("Adventurer", makePlayerStats(), makePlayerSprite()) {
    m_weapons.emplace_back("An Old Sword", 5, 0);
    m_armor_pieces.emplace_back("Rags", ArmorSlot::Head, 0.0f, 0.0f, 0.2f);
    m_armor_pieces.emplace_back("Rags", ArmorSlot::Torso, 0.0f, 0.0f, 0.5f);
    m_armor_pieces.emplace_back("Rags", ArmorSlot::Legs, 0.0f, 0.0f, 0.3f);
    m_armor_pieces.emplace_back("Rags", ArmorSlot::Shoes, 0.0f, 0.0f, 0.0f);
    m_equipped_armor[static_cast<int>(ArmorSlot::Head)] = 0;
    m_equipped_armor[static_cast<int>(ArmorSlot::Torso)] = 1;
    m_equipped_armor[static_cast<int>(ArmorSlot::Legs)] = 2;
    m_equipped_armor[static_cast<int>(ArmorSlot::Shoes)] = 3;
}

void Player::reset() {
    m_stats = makePlayerStats();
    m_level = 1;
    m_experience = 0;
    m_sharpness_turns = 0;
    m_invis_turns = 0;
    m_shotgun_reload = 2;
    m_shotgun_carry = 1;
    m_shotgun_damage = 10;
    m_inventory = {};
    m_skills = {};
    m_needs = {};
    m_flags = {};
    m_effects.clear();
}

PlayerInventory& Player::inventory() { return m_inventory; }
const PlayerInventory& Player::inventory() const { return m_inventory; }
PlayerSkills& Player::skills() { return m_skills; }
const PlayerSkills& Player::skills() const { return m_skills; }
PlayerNeeds& Player::needs() { return m_needs; }
const PlayerNeeds& Player::needs() const { return m_needs; }
PlayerFlags& Player::flags() { return m_flags; }
const PlayerFlags& Player::flags() const { return m_flags; }
EffectHolder& Player::effects() { return m_effects; }
const EffectHolder& Player::effects() const { return m_effects; }

int Player::level() const { return m_level; }
int Player::experience() const { return m_experience; }

void Player::addExperience(int amount, std::string& log) {
    m_experience += amount;
    if (m_experience >= 10) {
        ++m_level;
        m_skills.points += 1;
        m_stats.max_hp += 5;
        m_stats.hp = m_stats.max_hp;
        m_experience %= 10;
        log += " NEW LEVEL " + std::to_string(m_level) + "! (+1 skill point, +5 max HP)";
    }
}

const std::vector<Weapon>& Player::weapons() const { return m_weapons; }
std::vector<Weapon>& Player::mutableWeapons() { return m_weapons; }

Weapon* Player::equippedWeapon() {
    if (m_weapons.empty()) return nullptr;
    return &m_weapons[m_equipped_weapon];
}
const Weapon* Player::equippedWeapon() const {
    if (m_weapons.empty()) return nullptr;
    return &m_weapons[m_equipped_weapon];
}
bool Player::equipWeapon(std::size_t idx) {
    if (idx >= m_weapons.size()) return false;
    m_equipped_weapon = idx;
    return true;
}
void Player::addWeapon(Weapon w) { m_weapons.push_back(std::move(w)); }
std::size_t Player::equippedWeaponIndex() const { return m_equipped_weapon; }

const std::vector<ArmorPiece>& Player::armorPieces() const { return m_armor_pieces; }
std::vector<ArmorPiece>& Player::mutableArmorPieces() { return m_armor_pieces; }

void Player::addArmorPiece(ArmorPiece p) { m_armor_pieces.push_back(std::move(p)); }

bool Player::equipArmor(ArmorSlot slot, std::size_t idx) {
    if (idx >= m_armor_pieces.size()) return false;
    if (m_armor_pieces[idx].slot() != slot) return false;
    m_equipped_armor[static_cast<int>(slot)] = idx;
    return true;
}

const ArmorPiece* Player::equippedArmor(ArmorSlot slot) const {
    auto it = m_equipped_armor.find(static_cast<int>(slot));
    if (it == m_equipped_armor.end()) return nullptr;
    return &m_armor_pieces[it->second];
}

float Player::totalResistance() const {
    float total = 0.0f;
    for (int s = 0; s < 4; ++s) {
        const ArmorPiece* p = equippedArmor(static_cast<ArmorSlot>(s));
        if (p) total += p->resistance();
    }
    return total;
}

float Player::totalThorns() const {
    float total = 0.0f;
    for (int s = 0; s < 4; ++s) {
        const ArmorPiece* p = equippedArmor(static_cast<ArmorSlot>(s));
        if (p) total += p->thorns();
    }
    return total;
}

float Player::totalDodge() const {
    float total = 0.0f;
    for (int s = 0; s < 4; ++s) {
        const ArmorPiece* p = equippedArmor(static_cast<ArmorSlot>(s));
        if (p) total += p->dodge();
    }
    return total;
}

bool Player::hasShield() const { return m_has_shield; }
void Player::giveShield() { m_has_shield = true; }
int Player::shieldResistance() const { return 50; }
int Player::parryChance() const { return 8; }

bool Player::learnedSharpWeapon() const { return m_learned_sharp; }
bool Player::learnedInvisibility() const { return m_learned_invis; }
void Player::learnSharpWeapon() { m_learned_sharp = true; }
void Player::learnInvisibility() { m_learned_invis = true; }
int Player::powerOfSharpness() const { return 2 + m_skills.mana_sharpness; }
int Player::powerOfInvisibility() const { return m_skills.invisibility_skill; }

bool Player::useHealPotion(std::string& msg) {
    if (m_inventory.heal_potions <= 0) { msg = "No heal potions."; return false; }
    if (m_stats.hp >= m_stats.max_hp) { msg = "HP is already full."; return false; }
    --m_inventory.heal_potions;
    const int heal = m_inventory.heal_potion_power * (1 + m_skills.medicine / 5);
    m_stats.hp = std::min(m_stats.max_hp, m_stats.hp + heal);
    msg = "Used heal potion (+" + std::to_string(heal) + " HP).";
    return true;
}

bool Player::useManaPotion(std::string& msg) {
    if (m_inventory.mana_potions <= 0) { msg = "No mana potions."; return false; }
    if (m_stats.mana >= m_stats.max_mana) { msg = "Mana already full."; return false; }
    --m_inventory.mana_potions;
    const int restore = m_inventory.mana_potion_power;
    m_stats.mana = std::min(m_stats.max_mana, m_stats.mana + restore);
    msg = "Used mana potion (+" + std::to_string(restore) + " mana).";
    return true;
}

bool Player::castSharpWeapon(std::string& msg) {
    constexpr int kManaCost = 20;
    if (!m_learned_sharp) { msg = "Sharp Weapon not learned."; return false; }
    if (m_sharpness_turns > 0) { msg = "Sharp Weapon already active."; return false; }
    if (m_stats.mana < kManaCost) { msg = "Not enough mana (need 20)."; return false; }
    m_stats.mana -= kManaCost;
    m_sharpness_turns = 3;
    msg = "Sharp Weapon activated! (+" + std::to_string(powerOfSharpness()) + " dmg, 3 hits)";
    return true;
}

int Player::consumeSharpnessBonus() {
    if (m_sharpness_turns <= 0) return 0;
    --m_sharpness_turns;
    return powerOfSharpness();
}

bool Player::castInvisibility(std::string& msg) {
    constexpr int kManaCost = 25;
    if (!m_learned_invis) { msg = "Invisibility not learned."; return false; }
    if (m_invis_turns > 0) { msg = "Already invisible."; return false; }
    if (m_stats.mana < kManaCost) { msg = "Not enough mana (need 25)."; return false; }
    m_stats.mana -= kManaCost;
    m_invis_turns = powerOfInvisibility();
    msg = "You vanished into shadows! (" + std::to_string(m_invis_turns) + " turns)";
    return true;
}

int Player::consumeInvisibilityTurn() {
    if (m_invis_turns <= 0) return 0;
    return m_invis_turns--;
}

int Player::rollAttackDamage(std::mt19937& rng) const {
    const Weapon* w = equippedWeapon();
    const int weapon_dmg = w ? w->baseDamage() : 0;
    const int effective_str = (w && m_stats.strength >= w->requiresStrength())
                                  ? m_stats.strength
                                  : std::max(0, m_stats.strength - 2);
    const int base = weapon_dmg + effective_str;

    std::uniform_int_distribution<int> roll(0, 3);
    const int rolled = std::max(1, base + roll(rng));

    std::uniform_int_distribution<int> chance(1, 100);
    const int crit_threshold = std::min(40, m_stats.luck * 4);
    const bool crit = chance(rng) <= crit_threshold;

    return crit ? rolled * 2 : rolled;
}

int Player::shotgunShellsReload() const { return m_shotgun_reload; }
int Player::shotgunShellsCarry() const { return m_shotgun_carry; }
int Player::shotgunDamage() const { return m_shotgun_damage; }

bool Player::shoot(std::string& msg) {
    if (m_shotgun_reload <= 0) { msg = "Shotgun is empty! Reload first."; return false; }
    --m_shotgun_reload;
    msg = "BOOM! Shotgun fired (" + std::to_string(m_shotgun_damage) + " dmg).";
    return true;
}

bool Player::reloadShotgun(std::string& msg) {
    if (m_shotgun_carry <= 0) { msg = "No shells to reload."; return false; }
    if (m_shotgun_reload >= 2) { msg = "Shotgun already loaded."; return false; }
    ++m_shotgun_reload;
    --m_shotgun_carry;
    msg = "Reloaded. (" + std::to_string(m_shotgun_reload) + "/2 shells)";
    return true;
}

}  // namespace dc

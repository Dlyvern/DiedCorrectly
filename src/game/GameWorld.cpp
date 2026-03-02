#include "game/GameWorld.h"

#include <chrono>
#include <sstream>

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

namespace dc {

namespace {

ftxui::Element pixel(char c, ftxui::Color primary, ftxui::Color secondary) {
    if (c == '#') return ftxui::text("  ") | ftxui::bgcolor(primary);
    if (c == '@') return ftxui::text("  ") | ftxui::bgcolor(secondary);
    return ftxui::text("  ") | ftxui::bgcolor(ftxui::Color::Black);
}

std::string fmtNeeds(float v) {
    if (v <= 10)  return "[!!]";
    if (v <= 30)  return "[LOW]";
    if (v <= 60)  return "[OK]";
    return "[FULL]";
}

EnemyType rollEnemyType(std::mt19937& rng, bool boss) {
    if (boss) return EnemyType::RatBoss;
    std::uniform_int_distribution<int> d(0, 2);
    return static_cast<EnemyType>(d(rng));
}

}  // namespace

GameWorld::GameWorld(std::string player_name)
    : m_player_name(std::move(player_name)),
      m_rng(static_cast<unsigned>(
          std::chrono::high_resolution_clock::now().time_since_epoch().count())) {
    m_log = "Welcome, " + m_player_name + "! Rest at the bonfire.";
}

int GameWorld::run() {
    using namespace ftxui;
    auto screen = ScreenInteractive::Fullscreen();
    m_exit_loop = screen.ExitLoopClosure();
    auto app = Renderer([&] { return renderUi(); });
    app = CatchEvent(app, [&](const Event& e) { return handleEvent(e); });
    screen.Loop(app);
    return 0;
}

void GameWorld::transitionTo(GameScreen screen) {
    m_screen = screen;
}

void GameWorld::spawnEnemy() {
    auto& flags = m_player.flags();
    const bool boss = flags.rat_boss_next;
    flags.rat_boss_next = false;
    const EnemyType type = rollEnemyType(m_rng, boss);
    m_enemy = Enemy::create(type, flags.current_stage);
    m_turn = 1;
    m_battle_over = false;
    m_log = "A " + m_enemy->name() + " appears! Press A to attack.";
}

void GameWorld::applyWeaponEffectsToEnemy() {
    const Weapon* w = m_player.equippedWeapon();
    if (!w || !m_enemy) return;
    for (const auto& eff : w->effects()) {
        if (!m_enemy->effects().hasEffect(eff.type)) {
            m_enemy->effects().applyEffect({eff.type, eff.damage_per_turn, eff.duration_turns});
            StatusEffect tmp{eff.type};
            m_log += " " + tmp.typeName() + " applied!";
        }
    }
}

void GameWorld::tickEffects() {
    if (!m_enemy) return;
    int dmg = 0;
    std::string elog;
    m_enemy->effects().tickEffects(dmg, elog);
    if (dmg > 0) {
        m_enemy->takeDamage(dmg);
        m_log += " Enemy DoT: " + elog;
    }
    int pdmg = 0;
    std::string plog;
    m_player.effects().tickEffects(pdmg, plog);
    if (pdmg > 0) {
        m_player.mutableStats().hp = std::max(0, m_player.mutableStats().hp - pdmg);
        m_log += " Player DoT: " + plog;
    }
}

void GameWorld::doPlayerAttack(int bonus_damage) {
    if (m_battle_over || !m_enemy) return;
    const int base = m_player.rollAttackDamage(m_rng);
    const int sharp = m_player.consumeSharpnessBonus();
    const int total = base + sharp + bonus_damage;
    m_enemy->takeDamage(total);
    m_log = "Turn " + std::to_string(m_turn) + ": You hit for " + std::to_string(total);
    if (sharp > 0) m_log += " (Sharp +" + std::to_string(sharp) + ")";
    applyWeaponEffectsToEnemy();
    if (!m_enemy->isAlive()) {
        handleVictory();
        return;
    }
    doEnemyTurn();
    ++m_turn;
}

void GameWorld::doEnemyTurn() {
    if (!m_enemy || m_battle_over) return;

    tickEffects();
    if (!m_player.isAlive()) { handleDefeat(); return; }
    if (!m_enemy->isAlive()) { handleVictory(); return; }

    std::string special_log;
    if (m_enemy->trySpecialAttack(m_rng, m_player, special_log)) {
        m_log += " | " + special_log;
        if (!m_player.isAlive()) { handleDefeat(); return; }
    }

    const int enemy_dmg = m_enemy->rollAttackDamage(m_rng);
    const float resistance = m_player.totalResistance();
    const int reduced = std::max(1, static_cast<int>(enemy_dmg - resistance));
    m_player.takeDamage(reduced);
    m_log += " | Enemy hit for " + std::to_string(reduced);
    if (!m_player.isAlive()) handleDefeat();
}

int GameWorld::rollDodge() {
    std::uniform_int_distribution<int> d(1, 100);
    const float dodge_chance = m_player.totalDodge() * 100.0f;
    return d(m_rng) <= static_cast<int>(dodge_chance) ? 1 : 0;
}

int GameWorld::rollCrit() {
    std::uniform_int_distribution<int> d(1, 100);
    const int threshold = std::min(40, m_player.stats().luck * 4);
    return d(m_rng) <= threshold ? 1 : 0;
}

int GameWorld::rollParry() {
    std::uniform_int_distribution<int> d(1, 100);
    return d(m_rng) <= m_player.parryChance() ? 1 : 0;
}

void GameWorld::handleVictory() {
    m_battle_over = true;
    auto& flags = m_player.flags();
    flags.killed_enemies += 1;

    std::ostringstream out;
    out << "Victory! Defeated " << m_enemy->name() << ".\n";
    out << "  +EXP: " << m_enemy->expReward()
        << "  +Gold: " << m_enemy->goldReward() << "\n";
    m_player.inventory().golds += m_enemy->goldReward();

    std::string exp_log;
    m_player.addExperience(m_enemy->expReward(), exp_log);
    if (!exp_log.empty()) out << exp_log << "\n";

    std::uniform_int_distribution<int> drop(1, 6);
    switch (drop(m_rng)) {
        case 1: m_player.inventory().heal_potions += 1; out << "  +1 Heal Potion\n"; break;
        case 2: m_player.inventory().meat += 1;         out << "  +1 Raw Meat\n"; break;
        case 3: m_player.inventory().mana_potions += 1; out << "  +1 Mana Potion\n"; break;
        case 4: m_player.inventory().fuel += 2;         out << "  +2 Fuel\n"; break;
        case 5: m_player.inventory().rock_upgrades += 5;out << "  +5 Rocks\n"; break;
        default: break;
    }

    std::uniform_int_distribution<int> mat(1, 5);
    if (mat(m_rng) <= 2) { m_player.inventory().scrap += 1;  out << "  +1 Scrap\n"; }
    if (mat(m_rng) == 4) { m_player.inventory().blade += 1;  out << "  +1 Blade\n"; }
    if (mat(m_rng) == 1) { m_player.inventory().tape += 1;   out << "  +1 Tape\n"; }
    if (mat(m_rng) == 3) { m_player.inventory().wire += 1;   out << "  +1 Wire\n"; }

    if (flags.killed_enemies % flags.stage_threshold == 0) {
        flags.current_stage += 1;
        flags.rat_boss_next = true;
        out << "  STAGE UP! Next fight: BOSS\n";
    }

    m_player.effects().clear();
    m_post_battle_log = out.str();
    transitionTo(GameScreen::PostBattle);
}

void GameWorld::handleDefeat() {
    m_battle_over = true;
    m_log = "You have died...";
    transitionTo(GameScreen::GameOver);
}

bool GameWorld::handleEvent(const ftxui::Event& event) {
    using ftxui::Event;
    if (event == Event::Escape || event == Event::Character('q') ||
        event == Event::Character('Q')) {
        if (m_exit_loop) m_exit_loop();
        return true;
    }
    switch (m_screen) {
        case GameScreen::Hub:          return handleHubEvent(event);
        case GameScreen::Battle:       return handleBattleEvent(event);
        case GameScreen::Inventory:    return handleInventoryEvent(event);
        case GameScreen::EquipClothes: return handleEquipClothesEvent(event);
        case GameScreen::EquipWeapon:  return handleEquipWeaponEvent(event);
        case GameScreen::Skills:       return handleSkillsEvent(event);
        case GameScreen::Workbench:    return handleWorkbenchEvent(event);
        case GameScreen::Shop:         return handleShopEvent(event);
        case GameScreen::Wizard:       return handleWizardEvent(event);
        case GameScreen::PostBattle:   return handlePostBattleEvent(event);
        case GameScreen::GameOver:     return handleGameOverEvent(event);
    }
    return false;
}

bool GameWorld::handleHubEvent(const ftxui::Event& event) {
    using ftxui::Event;
    auto& needs = m_player.needs();
    auto& inv = m_player.inventory();
    auto& flags = m_player.flags();

    if (event == Event::Character('1')) {
        spawnEnemy();
        transitionTo(GameScreen::Battle);
        return true;
    }
    if (event == Event::Character('2') && flags.find_wizard) {
        transitionTo(GameScreen::Wizard);
        return true;
    }
    if (event == Event::Character('3')) {
        if (needs.sleep_val < 100) {
            needs.sleep_val = 100.0f;
            m_player.mutableStats().hp = std::min(
                m_player.stats().max_hp, m_player.stats().hp + 10);
            m_log = "You slept well. (+10 HP, Sleep restored)";
        } else {
            m_log = "You are not tired.";
        }
        return true;
    }
    if (event == Event::Character('4')) {
        if (inv.meat > 0 && needs.hunger < 100) {
            if (m_fire_burns) {
                m_player.mutableStats().hp = std::min(
                    m_player.stats().max_hp, m_player.stats().hp + 10);
                needs.hunger = std::min(100.0f, needs.hunger + 50.0f);
                --inv.meat;
                if (m_fire_duration > 0) --m_fire_duration;
                m_log = "Delicious warm meal. (+10 HP, +50 Hunger)";
            } else {
                m_player.mutableStats().hp = std::min(
                    m_player.stats().max_hp, m_player.stats().hp + 5);
                needs.hunger = std::min(100.0f, needs.hunger + 40.0f);
                --inv.meat;
                m_log = "Raw meat. Disgusting but filling. (+5 HP, +40 Hunger)";
            }
        } else if (inv.meat <= 0) {
            m_log = "No food!";
        } else {
            m_log = "Not hungry.";
        }
        return true;
    }
    if (event == Event::Character('5')) {
        if (needs.thirsty < 100) {
            if (m_fire_burns) {
                needs.thirsty = 100.0f;
                m_player.mutableStats().hp = std::min(
                    m_player.stats().max_hp, m_player.stats().hp + 5);
                if (m_fire_duration > 0) --m_fire_duration;
                m_log = "Clean boiled water. (+5 HP, Thirst restored)";
            } else {
                needs.thirsty = std::min(100.0f, needs.thirsty + 50.0f);
                m_player.mutableStats().hp = std::max(0, m_player.stats().hp - 5);
                m_log = "Dirty water. Bleh. (-5 HP, +50 Thirst)";
            }
        } else {
            m_log = "Not thirsty.";
        }
        return true;
    }
    if (event == Event::Character('6')) {
        transitionTo(GameScreen::Skills);
        return true;
    }
    if (event == Event::Character('7')) {
        transitionTo(GameScreen::Shop);
        return true;
    }
    if (event == Event::Character('8')) {
        transitionTo(GameScreen::Inventory);
        return true;
    }
    if (event == Event::Character('9')) {
        transitionTo(GameScreen::Workbench);
        return true;
    }
    if (event == Event::Character('f') || event == Event::Character('F')) {
        if (inv.fuel > 0) {
            --inv.fuel;
            m_fire_burns = true;
            m_fire_duration += 3;
            m_log = "You lit the fire. (" + std::to_string(m_fire_duration) + " turns)";
        } else {
            m_log = "No fuel!";
        }
        return true;
    }
    if (event == Event::Character('w') || event == Event::Character('W')) {
        if (m_fire_burns && m_fire_duration > 0) {
            m_player.mutableStats().hp = std::min(
                m_player.stats().max_hp, m_player.stats().hp + 10);
            --m_fire_duration;
            m_log = "Warm and cozy. (+10 HP)";
        } else {
            m_log = "No fire to warm by.";
        }
        return true;
    }
    if (event == Event::Character('0')) {
        needs.hunger = std::max(0.0f, needs.hunger - 20.0f);
        needs.thirsty = std::max(0.0f, needs.thirsty - 15.0f);
        needs.sleep_val = std::max(0.0f, needs.sleep_val - 25.0f);
        std::uniform_int_distribution<int> path(1, 4);
        const int r = path(m_rng);
        if (r == 1) {
            inv.golds += 15;
            m_log = "You found 15 golds in the dungeon!";
        } else if (r == 2) {
            inv.scrap += 2;
            m_log = "You found 2 scrap in the dungeon.";
        } else if (r == 3) {
            if (!flags.find_wizard) {
                flags.find_wizard = true;
                m_log = "You discovered a mysterious wizard's tower!";
            } else {
                inv.keys += 1;
                m_log = "You found a key.";
            }
        } else {
            inv.rock_upgrades += 3;
            m_log = "You found 3 rocks.";
        }
        return true;
    }
    return false;
}

bool GameWorld::handleBattleEvent(const ftxui::Event& event) {
    using ftxui::Event;
    if (m_battle_over) {
        if (event == Event::Character('r') || event == Event::Character('R')) {
            spawnEnemy();
            return true;
        }
        return false;
    }

    if (event == Event::Character('1') || event == Event::Return ||
        event == Event::Character('a') || event == Event::Character('A')) {
        doPlayerAttack();
        return true;
    }
    if (event == Event::Character('2')) {
        std::string msg;
        if (m_player.shoot(msg) && m_enemy) {
            m_enemy->takeDamage(m_player.shotgunDamage());
            m_log = "Turn " + std::to_string(m_turn) + ": " + msg;
            if (!m_enemy->isAlive()) { handleVictory(); return true; }
            doEnemyTurn();
            ++m_turn;
        } else {
            m_log = msg;
        }
        return true;
    }
    if (event == Event::Character('3')) {
        std::string msg;
        m_player.reloadShotgun(msg);
        m_log = msg;
        return true;
    }
    if (event == Event::Character('4')) {
        std::string msg;
        const bool used = m_player.useHealPotion(msg);
        m_log = "Turn " + std::to_string(m_turn) + ": " + msg;
        if (used) { doEnemyTurn(); ++m_turn; }
        return true;
    }
    if (event == Event::Character('5')) {
        std::string msg;
        const bool used = m_player.useManaPotion(msg);
        m_log = "Turn " + std::to_string(m_turn) + ": " + msg;
        if (used) { doEnemyTurn(); ++m_turn; }
        return true;
    }
    if (event == Event::Character('6') && m_player.hasShield() && m_enemy) {
        const int dmg = m_enemy->rollAttackDamage(m_rng);
        const int shielded = std::max(1, (dmg * m_player.shieldResistance()) / 100);
        m_player.takeDamage(shielded);
        m_enemy->takeDamage(m_player.rollAttackDamage(m_rng));
        m_log = "Turn " + std::to_string(m_turn) + ": Shield block! Took " +
                std::to_string(shielded) + " dmg.";
        if (!m_player.isAlive()) handleDefeat();
        else if (!m_enemy->isAlive()) handleVictory();
        else ++m_turn;
        return true;
    }
    if (event == Event::Character('7')) {
        std::string msg;
        const bool used = m_player.castSharpWeapon(msg);
        m_log = "Turn " + std::to_string(m_turn) + ": " + msg;
        if (used) { doEnemyTurn(); ++m_turn; }
        return true;
    }
    if (event == Event::Character('8')) {
        std::string msg;
        const bool used = m_player.castInvisibility(msg);
        m_log = "Turn " + std::to_string(m_turn) + ": " + msg;
        if (used) { doEnemyTurn(); ++m_turn; }
        return true;
    }
    if (event == Event::Character('9')) {
        if (rollParry() && m_enemy) {
            const int triple = m_player.rollAttackDamage(m_rng) * 3;
            m_enemy->takeDamage(triple);
            m_log = "Turn " + std::to_string(m_turn) + ": PARRY! Counter for " +
                    std::to_string(triple) + "!";
            if (!m_enemy->isAlive()) handleVictory();
            else ++m_turn;
        } else if (m_enemy) {
            const int penalty = m_enemy->rollAttackDamage(m_rng);
            m_player.takeDamage(static_cast<int>(penalty * 1.5f));
            m_log = "Turn " + std::to_string(m_turn) + ": Parry failed! Took extra damage.";
            if (!m_player.isAlive()) handleDefeat();
            else ++m_turn;
        }
        return true;
    }
    if (event == Event::Character('b') || event == Event::Character('B')) {
        transitionTo(GameScreen::Hub);
        m_log = "You fled from battle!";
        auto& needs = m_player.needs();
        needs.hunger = std::max(0.0f, needs.hunger - 10.0f);
        needs.thirsty = std::max(0.0f, needs.thirsty - 8.0f);
        needs.sleep_val = std::max(0.0f, needs.sleep_val - 12.0f);
        return true;
    }
    return false;
}

bool GameWorld::handleInventoryEvent(const ftxui::Event& event) {
    using ftxui::Event;
    if (event == Event::Character('1')) {
        m_equip_slot = 0;
        m_equip_armor_idx = 0;
        transitionTo(GameScreen::EquipClothes);
        return true;
    }
    if (event == Event::Character('2')) {
        m_equip_weapon_idx = static_cast<int>(m_player.equippedWeaponIndex());
        transitionTo(GameScreen::EquipWeapon);
        return true;
    }
    if (event == Event::Character('0') || event == Event::Escape) {
        transitionTo(GameScreen::Hub);
        return true;
    }
    return false;
}

bool GameWorld::handleEquipClothesEvent(const ftxui::Event& event) {
    using ftxui::Event;
    const auto slot = static_cast<ArmorSlot>(m_equip_slot);
    std::vector<std::size_t> indices;
    for (std::size_t i = 0; i < m_player.armorPieces().size(); ++i) {
        if (m_player.armorPieces()[i].slot() == slot) indices.push_back(i);
    }

    if (event == Event::Character('1') || event == Event::ArrowRight) {
        if (m_equip_armor_idx < static_cast<int>(indices.size()) - 1) ++m_equip_armor_idx;
        return true;
    }
    if (event == Event::Character('2') || event == Event::ArrowLeft) {
        if (m_equip_armor_idx > 0) --m_equip_armor_idx;
        return true;
    }
    if (event == Event::ArrowDown) {
        m_equip_slot = (m_equip_slot + 1) % 4;
        m_equip_armor_idx = 0;
        return true;
    }
    if (event == Event::ArrowUp) {
        m_equip_slot = (m_equip_slot + 3) % 4;
        m_equip_armor_idx = 0;
        return true;
    }
    if (event == Event::Return && !indices.empty()) {
        m_player.equipArmor(slot, indices[m_equip_armor_idx]);
        m_log = "Equipped " + m_player.armorPieces()[indices[m_equip_armor_idx]].name();
        return true;
    }
    if (event == Event::Character('0')) {
        transitionTo(GameScreen::Inventory);
        return true;
    }
    return false;
}

bool GameWorld::handleEquipWeaponEvent(const ftxui::Event& event) {
    using ftxui::Event;
    const int count = static_cast<int>(m_player.weapons().size());
    if (event == Event::ArrowRight || event == Event::Character('1')) {
        if (m_equip_weapon_idx < count - 1) ++m_equip_weapon_idx;
        return true;
    }
    if (event == Event::ArrowLeft || event == Event::Character('2')) {
        if (m_equip_weapon_idx > 0) --m_equip_weapon_idx;
        return true;
    }
    if (event == Event::Return) {
        m_player.equipWeapon(m_equip_weapon_idx);
        m_log = "Equipped " + m_player.weapons()[m_equip_weapon_idx].name();
        return true;
    }
    if (event == Event::Character('0')) {
        transitionTo(GameScreen::Inventory);
        return true;
    }
    return false;
}

bool GameWorld::handleSkillsEvent(const ftxui::Event& event) {
    using ftxui::Event;
    auto& sk = m_player.skills();
    auto spend = [&](int& skill, const char* name) {
        if (sk.points > 0) { ++skill; --sk.points; m_log = std::string(name) + " upgraded!"; }
        else m_log = "No skill points.";
    };
    if (event == Event::Character('1')) { spend(sk.medicine, "Medicine"); return true; }
    if (event == Event::Character('2')) { spend(sk.master_of_weapons, "Master of Weapons"); return true; }
    if (event == Event::Character('3')) { spend(sk.damage_resistance, "Damage Resistance"); return true; }
    if (event == Event::Character('4')) { spend(sk.science, "Science"); return true; }
    if (event == Event::Character('5')) { spend(sk.deep_pockets, "Deep Pockets"); return true; }
    if (event == Event::Character('6')) { spend(sk.lucky_skill, "Lucky"); m_player.mutableStats().luck += 1; return true; }
    if (event == Event::Character('7')) { spend(sk.mana_sharpness, "Mana Sharpness"); return true; }
    if (event == Event::Character('8')) { spend(sk.invisibility_skill, "Invisibility"); return true; }
    if (event == Event::Character('0')) { transitionTo(GameScreen::Hub); return true; }
    return false;
}

bool GameWorld::handleWorkbenchEvent(const ftxui::Event& event) {
    using ftxui::Event;
    const int wcount = static_cast<int>(m_player.weapons().size());
    if (event == Event::ArrowRight || event == Event::Character('n')) {
        if (m_workbench_weapon_idx < wcount - 1) ++m_workbench_weapon_idx;
        return true;
    }
    if (event == Event::ArrowLeft || event == Event::Character('p')) {
        if (m_workbench_weapon_idx > 0) --m_workbench_weapon_idx;
        return true;
    }
    if (m_workbench_weapon_idx < wcount) {
        auto& w = m_player.mutableWeapons()[m_workbench_weapon_idx];
        auto& inv = m_player.inventory();
        CraftingMaterials mats{inv.scrap, inv.blade, inv.tape, inv.wire,
                               inv.poison_berries, inv.cooling_radiator, inv.flint};

        if (event == Event::Character('1')) {
            if (w.tryAddEffect(EffectType::Poison, mats)) {
                inv.scrap = mats.scrap; inv.tape = mats.tape; inv.poison_berries = mats.poison_berries;
                m_log = w.name() + ": Poison effect added!";
            } else m_log = "Cannot add Poison (no slots or missing mats).";
            return true;
        }
        if (event == Event::Character('2')) {
            if (w.tryAddEffect(EffectType::Electricity, mats)) {
                inv.scrap = mats.scrap; inv.tape = mats.tape; inv.wire = mats.wire;
                m_log = w.name() + ": Electricity effect added!";
            } else m_log = "Cannot add Electricity.";
            return true;
        }
        if (event == Event::Character('3')) {
            if (w.tryAddEffect(EffectType::Fire, mats)) {
                inv.scrap = mats.scrap; inv.tape = mats.tape; inv.flint = mats.flint;
                m_log = w.name() + ": Fire effect added!";
            } else m_log = "Cannot add Fire.";
            return true;
        }
        if (event == Event::Character('4')) {
            if (w.tryAddEffect(EffectType::Bleeding, mats)) {
                inv.scrap = mats.scrap; inv.blade = mats.blade; inv.tape = mats.tape;
                m_log = w.name() + ": Bleeding effect added!";
            } else m_log = "Cannot add Bleeding.";
            return true;
        }
        if (event == Event::Character('5')) {
            if (w.tryAddEffect(EffectType::Frost, mats)) {
                inv.scrap = mats.scrap; inv.tape = mats.tape; inv.cooling_radiator = mats.cooling_radiator;
                m_log = w.name() + ": Frost effect added!";
            } else m_log = "Cannot add Frost.";
            return true;
        }
        if (event == Event::Character('u') || event == Event::Character('U')) {
            if (inv.rock_upgrades >= w.rocksRequiredForUpgrade()) {
                w.upgrade(inv.rock_upgrades);
                m_log = w.name() + " upgraded to level " + std::to_string(w.level()) + "!";
            } else {
                m_log = "Need " + std::to_string(w.rocksRequiredForUpgrade()) + " rocks to upgrade.";
            }
            return true;
        }
    }
    if (event == Event::Character('0')) { transitionTo(GameScreen::Hub); return true; }
    return false;
}

bool GameWorld::handleShopEvent(const ftxui::Event& event) {
    using ftxui::Event;
    auto& inv = m_player.inventory();

    auto buy = [&](int cost, const char* name, auto apply) {
        if (inv.golds >= cost) { inv.golds -= cost; apply(); m_log = std::string("Bought ") + name; }
        else m_log = "Not enough golds.";
    };

    if (event == Event::Character('1')) {
        buy(30, "Heal Potion", [&] { ++inv.heal_potions; });
        return true;
    }
    if (event == Event::Character('2')) {
        buy(25, "Mana Potion", [&] { ++inv.mana_potions; });
        return true;
    }
    if (event == Event::Character('3')) {
        buy(20, "Fuel x3", [&] { inv.fuel += 3; });
        return true;
    }
    if (event == Event::Character('4')) {
        buy(50, "Dagger", [&] {
            m_player.addWeapon(Weapon("Dagger", 7, 2));
            m_log = "Bought Dagger!";
        });
        return true;
    }
    if (event == Event::Character('5')) {
        buy(80, "Machete", [&] {
            m_player.addWeapon(Weapon("Machete", 9, 4));
            m_log = "Bought Machete!";
        });
        return true;
    }
    if (event == Event::Character('6')) {
        buy(120, "Katana", [&] {
            m_player.addWeapon(Weapon("Katana", 12, 6));
            m_log = "Bought Katana!";
        });
        return true;
    }
    if (event == Event::Character('7')) {
        buy(150, "Axe", [&] {
            m_player.addWeapon(Weapon("Axe", 14, 8));
            m_log = "Bought Axe!";
        });
        return true;
    }
    if (event == Event::Character('8')) {
        buy(100, "Wood Shield", [&] { m_player.giveShield(); });
        return true;
    }
    if (event == Event::Character('0')) { transitionTo(GameScreen::Hub); return true; }
    return false;
}

bool GameWorld::handleWizardEvent(const ftxui::Event& event) {
    using ftxui::Event;
    if (event == Event::Character('1')) {
        if (!m_player.learnedSharpWeapon()) {
            if (m_player.inventory().golds >= 80) {
                m_player.inventory().golds -= 80;
                m_player.learnSharpWeapon();
                m_log = "Learned Sharp Weapon! (Cost: 80g)";
            } else m_log = "Need 80 golds.";
        } else m_log = "Already learned Sharp Weapon.";
        return true;
    }
    if (event == Event::Character('2')) {
        if (!m_player.learnedInvisibility()) {
            if (m_player.inventory().golds >= 120) {
                m_player.inventory().golds -= 120;
                m_player.learnInvisibility();
                m_log = "Learned Invisibility! (Cost: 120g)";
            } else m_log = "Need 120 golds.";
        } else m_log = "Already learned Invisibility.";
        return true;
    }
    if (event == Event::Character('0')) { transitionTo(GameScreen::Hub); return true; }
    return false;
}

bool GameWorld::handlePostBattleEvent(const ftxui::Event& event) {
    if (event == ftxui::Event::Return || event == ftxui::Event::Character(' ') ||
        event == ftxui::Event::Character('c') || event == ftxui::Event::Character('C')) {
        auto& needs = m_player.needs();
        needs.hunger = std::max(0.0f, needs.hunger - 3.5f);
        needs.thirsty = std::max(0.0f, needs.thirsty - 4.5f);
        needs.sleep_val = std::max(0.0f, needs.sleep_val - 5.5f);
        transitionTo(GameScreen::Hub);
        return true;
    }
    return false;
}

bool GameWorld::handleGameOverEvent(const ftxui::Event& event) {
    if (event == ftxui::Event::Character('r') || event == ftxui::Event::Character('R')) {
        m_player.reset();
        m_enemy.reset();
        m_fire_burns = false;
        m_fire_duration = 0;
        m_log = "Welcome back. Try again.";
        transitionTo(GameScreen::Hub);
        return true;
    }
    return false;
}

ftxui::Element GameWorld::renderSprite(const std::vector<std::string>& sprite,
                                          ftxui::Color primary,
                                          ftxui::Color secondary) const {
    using namespace ftxui;
    Elements rows;
    for (const auto& row : sprite) {
        Elements pixels;
        for (char c : row) pixels.push_back(pixel(c, primary, secondary));
        rows.push_back(hbox(std::move(pixels)));
    }
    return vbox(std::move(rows)) | border;
}

ftxui::Element GameWorld::renderEffectTags(const EffectHolder& h) const {
    using namespace ftxui;
    Elements tags;
    for (const auto& e : h.activeEffects()) {
        StatusEffect tmp = e;
        Color c = Color::White;
        switch (e.type) {
            case EffectType::Fire:        c = Color::Red;       break;
            case EffectType::Frost:       c = Color::Cyan;      break;
            case EffectType::Poison:      c = Color::Green;     break;
            case EffectType::Bleeding:    c = Color::RGB(200,0,0); break;
            case EffectType::Electricity: c = Color::Yellow;    break;
        }
        tags.push_back(text(tmp.typeName() + "(" + std::to_string(e.turns_remaining) + ")") |
                       color(c));
    }
    if (tags.empty()) return text("");
    return hbox(std::move(tags));
}

ftxui::Element GameWorld::renderPlayerSidePanel() const {
    using namespace ftxui;
    const auto& s = m_player.stats();
    const auto& inv = m_player.inventory();
    const Weapon* w = m_player.equippedWeapon();
    Elements lines{
        text(m_player_name) | bold | color(Color::CyanLight),
        separator(),
        text("HP:   " + std::to_string(s.hp) + "/" + std::to_string(s.max_hp)),
        text("Mana: " + std::to_string(s.mana) + "/" + std::to_string(s.max_mana)),
        text("Armor:" + std::to_string(s.armor) +
             " Res:" + std::to_string(static_cast<int>(m_player.totalResistance()))),
        text("Str:  " + std::to_string(s.strength) +
             "  Luck:" + std::to_string(s.luck)),
        text("Weapon: " + (w ? w->name() : "none") +
             " (dmg " + (w ? std::to_string(w->baseDamage()) : "0") + ")"),
        separator(),
        text("Heal:" + std::to_string(inv.heal_potions) +
             " Mana:" + std::to_string(inv.mana_potions) +
             " Ammo:" + std::to_string(m_player.shotgunShellsReload()) + "/2"),
        text("Gold:" + std::to_string(inv.golds) +
             " Lvl:" + std::to_string(m_player.level())),
        renderEffectTags(m_player.effects()),
    };
    return vbox(std::move(lines)) | border | size(WIDTH, EQUAL, 40);
}

ftxui::Element GameWorld::renderEnemySidePanel() const {
    using namespace ftxui;
    if (!m_enemy) return text("") | border | size(WIDTH, EQUAL, 40);
    const auto& s = m_enemy->stats();
    Elements lines{
        text(m_enemy->name()) | bold | color(Color::RGB(255, 100, 100)),
        separator(),
        text("HP:    " + std::to_string(s.hp) + "/" + std::to_string(s.max_hp)),
        text("Armor: " + std::to_string(s.armor)),
        text("Dmg:   " + std::to_string(s.base_damage)),
        renderEffectTags(m_enemy->effects()),
    };
    return vbox(std::move(lines)) | border | size(WIDTH, EQUAL, 40);
}

ftxui::Element GameWorld::renderNeedsBars() const {
    using namespace ftxui;
    const auto& n = m_player.needs();
    auto needColor = [](float v) {
        if (v <= 10) return Color::Red;
        if (v <= 30) return Color::Yellow;
        return Color::Green;
    };
    return hbox({
        text("Hunger:" + fmtNeeds(n.hunger)) | color(needColor(n.hunger)),
        text("  Thirst:" + fmtNeeds(n.thirsty)) | color(needColor(n.thirsty)),
        text("  Sleep:" + fmtNeeds(n.sleep_val)) | color(needColor(n.sleep_val)),
        text("  Fire:" + std::string(m_fire_burns && m_fire_duration > 0 ? "[ON]" : "[OFF]")) |
            color(m_fire_burns ? Color::RGB(255, 165, 0) : Color::GrayDark),
    });
}

ftxui::Element GameWorld::renderHub() const {
    using namespace ftxui;

    const Element bonfire = vbox({
        text("     ,    ,    ") | color(Color::RGB(255, 80, 0)),
        text("    /)  ,(\\   ") | color(Color::RGB(255, 130, 0)),
        text("   //    \\\\  ") | color(Color::RGB(255, 200, 0)),
        text("  //  ()  \\\\  ") | color(Color::RGB(255, 80, 0)),
        text(" ##############") | color(Color::RGB(80, 50, 20)),
    });

    const Element menu = vbox({
        text("─── BONFIRE ───") | bold | hcenter,
        text("1: Fight       7: Shop(Farrier)"),
        text("2: Wizard      8: Inventory"),
        text("3: Sleep       9: Workbench"),
        text("4: Eat         0: Search dungeon"),
        text("5: Drink       F: Light fire"),
        text("6: Skills      W: Warm up"),
        text("Q: Quit"),
    }) | border;

    return vbox({
               text("~ DiedCorrectly ~") | bold | hcenter | color(Color::White),
               renderNeedsBars() | hcenter,
               separator(),
               hbox({
                   renderPlayerSidePanel(),
                   separator(),
                   vbox({bonfire, text(""), menu}) | flex,
               }) | flex,
               separator(),
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderBattle() const {
    using namespace ftxui;

    const Element left = vbox({
        renderPlayerSidePanel(),
        text(""),
        renderSprite(m_player.sprite(),
                       Color::RGB(80, 190, 255), Color::White),
    });

    const Element right = m_enemy ? vbox({
        renderEnemySidePanel(),
        text(""),
        renderSprite(m_enemy->sprite(),
                       m_enemy->type() == EnemyType::RatBoss
                           ? Color::RGB(180, 0, 0)
                       : m_enemy->type() == EnemyType::Org
                           ? Color::RGB(0, 120, 30)
                       : m_enemy->type() == EnemyType::Goblin
                           ? Color::RGB(80, 200, 50)
                           : Color::RGB(139, 90, 43),
                       Color::RGB(255, 60, 60)),
    }) : text("No enemy") | flex;

    const Element controls = vbox({
        text("1/A:Attack  2:Shoot  3:Reload  4:Heal  5:Mana"),
        text("6:Shield    7:Sharp  8:Invis   9:Parry  B:Flee"),
    }) | color(Color::GrayDark);

    return vbox({
               text("─── BATTLE ─── Turn " + std::to_string(m_turn) + " ───") |
                   bold | hcenter | color(Color::RGB(255, 100, 100)),
               controls | hcenter,
               separator(),
               hbox({left | flex, separator(), right | flex}) | flex,
               separator(),
               text("Battle Log") | bold,
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderInventory() const {
    using namespace ftxui;
    const auto& inv = m_player.inventory();
    const auto& needs = m_player.needs();
    const Weapon* w = m_player.equippedWeapon();

    auto slotName = [&](ArmorSlot s) -> std::string {
        const ArmorPiece* p = m_player.equippedArmor(s);
        return p ? p->name() : "none";
    };

    return vbox({
               text("─── INVENTORY ───") | bold | hcenter,
               separator(),
               hbox({
                   vbox({
                       text("CONSUMABLES") | bold,
                       text("Heal Potions: " + std::to_string(inv.heal_potions)),
                       text("Mana Potions: " + std::to_string(inv.mana_potions)),
                       text("Fuel: " + std::to_string(inv.fuel)),
                       text("Meat: " + std::to_string(inv.meat)),
                       text("Golds: " + std::to_string(inv.golds)),
                       separator(),
                       text("MATERIALS") | bold,
                       text("Scrap:" + std::to_string(inv.scrap) +
                            "  Blade:" + std::to_string(inv.blade)),
                       text("Tape:" + std::to_string(inv.tape) +
                            "  Wire:" + std::to_string(inv.wire)),
                       text("Rocks:" + std::to_string(inv.rock_upgrades)),
                       text("Poison Berries:" + std::to_string(inv.poison_berries)),
                       text("Cooling Rad:" + std::to_string(inv.cooling_radiator)),
                       text("Flint:" + std::to_string(inv.flint)),
                   }) | border | flex,
                   vbox({
                       text("EQUIPMENT") | bold,
                       text("Weapon: " + (w ? w->name() : "none")),
                       text("Head:  " + slotName(ArmorSlot::Head)),
                       text("Torso: " + slotName(ArmorSlot::Torso)),
                       text("Legs:  " + slotName(ArmorSlot::Legs)),
                       text("Shoes: " + slotName(ArmorSlot::Shoes)),
                       text("Shield:" + std::string(m_player.hasShield() ? "Wood Shield" : "none")),
                       separator(),
                       text("Hunger: " + fmtNeeds(needs.hunger)),
                       text("Thirst: " + fmtNeeds(needs.thirsty)),
                       text("Sleep:  " + fmtNeeds(needs.sleep_val)),
                   }) | border | flex,
               }) | flex,
               separator(),
               text("1: Change Clothes   2: Change Weapon   0: Back") | color(Color::GrayDark),
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderEquipClothes() const {
    using namespace ftxui;
    const char* slotNames[] = {"Head", "Torso", "Legs", "Shoes"};
    const ArmorSlot slot = static_cast<ArmorSlot>(m_equip_slot);
    std::vector<std::size_t> indices;
    for (std::size_t i = 0; i < m_player.armorPieces().size(); ++i)
        if (m_player.armorPieces()[i].slot() == slot) indices.push_back(i);

    Elements items;
    for (int i = 0; i < static_cast<int>(indices.size()); ++i) {
        const auto& p = m_player.armorPieces()[indices[i]];
        const bool sel = (i == m_equip_armor_idx);
        items.push_back(
            text((sel ? "> " : "  ") + p.name() +
                 " res:" + std::to_string(static_cast<int>(p.resistance())) +
                 " thorn:" + std::to_string(static_cast<int>(p.thorns()))) |
            (sel ? bold : nothing));
    }

    return vbox({
               text("─── EQUIP CLOTHES ───") | bold | hcenter,
               text("Slot: " + std::string(slotNames[m_equip_slot])) | bold,
               text("Up/Down: change slot   Left/Right or 1/2: browse   Enter: equip   0: back") |
                   color(Color::GrayDark),
               separator(),
               vbox(std::move(items)) | border | flex,
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderEquipWeapon() const {
    using namespace ftxui;
    Elements items;
    for (int i = 0; i < static_cast<int>(m_player.weapons().size()); ++i) {
        const auto& w = m_player.weapons()[i];
        const bool sel = (i == m_equip_weapon_idx);
        items.push_back(
            text((sel ? "> " : "  ") + w.name() +
                 " dmg:" + std::to_string(w.baseDamage()) +
                 " str:" + std::to_string(w.requiresStrength()) +
                 " lv" + std::to_string(w.level())) |
            (sel ? bold : nothing));
    }
    return vbox({
               text("─── CHANGE WEAPON ───") | bold | hcenter,
               text("Left/Right or 1/2: browse   Enter: equip   0: back") | color(Color::GrayDark),
               separator(),
               vbox(std::move(items)) | border | flex,
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderSkills() const {
    using namespace ftxui;
    const auto& sk = m_player.skills();
    return vbox({
               text("─── SKILLS  (Points: " + std::to_string(sk.points) + ") ───") |
                   bold | hcenter,
               separator(),
               text("1: Medicine         lv" + std::to_string(sk.medicine) + " (heal potion +HP)"),
               text("2: Master of Weapons lv" + std::to_string(sk.master_of_weapons) + " (weapon dmg)"),
               text("3: Damage Resistance lv" + std::to_string(sk.damage_resistance) + " (reduce dmg)"),
               text("4: Science           lv" + std::to_string(sk.science) + " (craft bonuses)"),
               text("5: Deep Pockets      lv" + std::to_string(sk.deep_pockets) + " (carry more)"),
               text("6: Lucky             lv" + std::to_string(sk.lucky_skill) + " (+1 Luck now!)"),
               text("7: Mana Sharpness    lv" + std::to_string(sk.mana_sharpness) + " (sharp dmg)"),
               text("8: Invisibility      lv" + std::to_string(sk.invisibility_skill) + " (invis turns)"),
               separator(),
               text("0: Back") | color(Color::GrayDark),
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderWorkbench() const {
    using namespace ftxui;
    const int wcount = static_cast<int>(m_player.weapons().size());
    const auto& inv = m_player.inventory();

    Elements wlist;
    for (int i = 0; i < wcount; ++i) {
        const bool sel = (i == m_workbench_weapon_idx);
        const auto& w = m_player.weapons()[i];
        wlist.push_back(text((sel ? "> " : "  ") + w.name() + " lv" +
                             std::to_string(w.level()) +
                             " dmg:" + std::to_string(w.baseDamage()) +
                             " slots:" + std::to_string(w.slotsRemaining())) |
                        (sel ? bold : nothing));
    }

    Elements effect_info;
    if (m_workbench_weapon_idx < wcount) {
        const auto& w = m_player.weapons()[m_workbench_weapon_idx];
        effect_info.push_back(text("Current effects:") | bold);
        for (const auto& e : w.effects()) {
            StatusEffect tmp{e.type};
            effect_info.push_back(text("  " + tmp.typeName()));
        }
        effect_info.push_back(separator());
        effect_info.push_back(text("Add effect (costs mats):"));
        effect_info.push_back(text("1:Poison  2:Electricity  3:Fire  4:Bleeding  5:Frost"));
        effect_info.push_back(text("U: Upgrade weapon (needs " +
                                   std::to_string(w.rocksRequiredForUpgrade()) + " rocks)"));
    }

    return vbox({
               text("─── WORKBENCH ───") | bold | hcenter,
               text("←/→ or P/N: browse weapons   0: Back") | color(Color::GrayDark),
               separator(),
               hbox({
                   vbox({text("WEAPONS") | bold, vbox(std::move(wlist))}) | border | flex,
                   vbox({
                       text("MATERIALS") | bold,
                       text("Scrap:" + std::to_string(inv.scrap) +
                            " Blade:" + std::to_string(inv.blade)),
                       text("Tape:" + std::to_string(inv.tape) +
                            " Wire:" + std::to_string(inv.wire)),
                       text("Rocks:" + std::to_string(inv.rock_upgrades)),
                       text("P.Berries:" + std::to_string(inv.poison_berries)),
                       text("CoolRad:" + std::to_string(inv.cooling_radiator)),
                       text("Flint:" + std::to_string(inv.flint)),
                   }) | border,
               }),
               vbox(std::move(effect_info)) | border,
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderShop() const {
    using namespace ftxui;
    const auto& inv = m_player.inventory();
    return vbox({
               text("─── FARRIER'S SHOP ───") | bold | hcenter | color(Color::RGB(210, 105, 30)),
               separator(),
               hbox({
                   renderSprite(m_farrier.sprite(),
                                  m_farrier.primaryColor(),
                                  m_farrier.secondaryColor()) | flex,
                   vbox({
                       text("Gold: " + std::to_string(inv.golds)) | bold,
                       separator(),
                       text("1: Heal Potion   (30g)"),
                       text("2: Mana Potion   (25g)"),
                       text("3: Fuel x3       (20g)"),
                       text("4: Dagger        (50g)  dmg:7  str:2"),
                       text("5: Machete       (80g)  dmg:9  str:4"),
                       text("6: Katana       (120g)  dmg:12 str:6"),
                       text("7: Axe          (150g)  dmg:14 str:8"),
                       text("8: Wood Shield  (100g)"),
                       separator(),
                       text("0: Leave"),
                   }) | border | flex,
               }),
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderWizard() const {
    using namespace ftxui;
    const auto& inv = m_player.inventory();
    return vbox({
               text("─── WIZARD ───") | bold | hcenter | color(Color::RGB(200, 100, 255)),
               separator(),
               hbox({
                   renderSprite(m_wizard.sprite(),
                                  m_wizard.primaryColor(),
                                  m_wizard.secondaryColor()) | flex,
                   vbox({
                       text("Gold: " + std::to_string(inv.golds)) | bold,
                       separator(),
                       text("1: Sharp Weapon  (80g)  ") |
                           color(m_player.learnedSharpWeapon() ? Color::GrayDark : Color::White),
                       text("   Cost 20 mana. +dmg for 3 hits."),
                       text("2: Invisibility  (120g)") |
                           color(m_player.learnedInvisibility() ? Color::GrayDark : Color::White),
                       text("   Cost 25 mana. Enemy skips turns."),
                       separator(),
                       text("0: Leave"),
                   }) | border | flex,
               }),
               paragraph(m_log) | border,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderPostBattle() const {
    using namespace ftxui;
    return vbox({
               text("─── VICTORY ───") | bold | hcenter | color(Color::YellowLight),
               separator(),
               paragraph(m_post_battle_log) | border | flex,
               separator(),
               text("Press C or Space to continue") | color(Color::GrayDark) | hcenter,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderGameOver() const {
    using namespace ftxui;
    return vbox({
               text("") | flex,
               text("────────────────────────") | hcenter,
               text("      GAME  OVER        ") | bold | hcenter | color(Color::Red),
               text("────────────────────────") | hcenter,
               text(""),
               text("R: Try Again   Q: Quit") | hcenter | color(Color::GrayDark),
               text("") | flex,
           }) |
           bgcolor(Color::Black) | color(Color::White) | flex;
}

ftxui::Element GameWorld::renderUi() const {
    switch (m_screen) {
        case GameScreen::Hub:          return renderHub();
        case GameScreen::Battle:       return renderBattle();
        case GameScreen::Inventory:    return renderInventory();
        case GameScreen::EquipClothes: return renderEquipClothes();
        case GameScreen::EquipWeapon:  return renderEquipWeapon();
        case GameScreen::Skills:       return renderSkills();
        case GameScreen::Workbench:    return renderWorkbench();
        case GameScreen::Shop:         return renderShop();
        case GameScreen::Wizard:       return renderWizard();
        case GameScreen::PostBattle:   return renderPostBattle();
        case GameScreen::GameOver:     return renderGameOver();
    }
    return ftxui::text("");
}

}  // namespace dc

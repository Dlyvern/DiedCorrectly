#pragma once

#include <functional>
#include <memory>
#include <random>
#include <string>

#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>

#include "game/Enemy.h"
#include "game/Npc.h"
#include "game/Player.h"

namespace dc {

enum class GameScreen {
    Hub,
    Battle,
    Inventory,
    EquipClothes,
    EquipWeapon,
    Skills,
    Workbench,
    Shop,
    Wizard,
    PostBattle,
    GameOver,
};

class GameWorld {
 public:
    explicit GameWorld(std::string player_name);
    int run();

 private:
    void transitionTo(GameScreen screen);
    void spawnEnemy();
    void doPlayerAttack(int bonus_damage = 0);
    void doEnemyTurn();
    void applyWeaponEffectsToEnemy();
    void tickEffects();
    void handleVictory();
    void handleDefeat();
    int rollDodge();
    int rollCrit();
    int rollParry();

    bool handleEvent(const ftxui::Event& event);
    bool handleHubEvent(const ftxui::Event& event);
    bool handleBattleEvent(const ftxui::Event& event);
    bool handleInventoryEvent(const ftxui::Event& event);
    bool handleEquipClothesEvent(const ftxui::Event& event);
    bool handleEquipWeaponEvent(const ftxui::Event& event);
    bool handleSkillsEvent(const ftxui::Event& event);
    bool handleWorkbenchEvent(const ftxui::Event& event);
    bool handleShopEvent(const ftxui::Event& event);
    bool handleWizardEvent(const ftxui::Event& event);
    bool handlePostBattleEvent(const ftxui::Event& event);
    bool handleGameOverEvent(const ftxui::Event& event);

    ftxui::Element renderUi() const;
    ftxui::Element renderHub() const;
    ftxui::Element renderBattle() const;
    ftxui::Element renderInventory() const;
    ftxui::Element renderEquipClothes() const;
    ftxui::Element renderEquipWeapon() const;
    ftxui::Element renderSkills() const;
    ftxui::Element renderWorkbench() const;
    ftxui::Element renderShop() const;
    ftxui::Element renderWizard() const;
    ftxui::Element renderPostBattle() const;
    ftxui::Element renderGameOver() const;

    ftxui::Element renderSprite(const std::vector<std::string>& sprite,
                                   ftxui::Color primary,
                                   ftxui::Color secondary) const;
    ftxui::Element renderEntityPanel(const Entity& e, bool is_player) const;
    ftxui::Element renderPlayerSidePanel() const;
    ftxui::Element renderEnemySidePanel() const;
    ftxui::Element renderNeedsBars() const;
    ftxui::Element renderEffectTags(const EffectHolder& h) const;

    std::string m_player_name;
    Player m_player;
    std::unique_ptr<Enemy> m_enemy;
    FarrierNpc m_farrier;
    WizardNpc m_wizard;

    GameScreen m_screen = GameScreen::Hub;
    std::mt19937 m_rng;
    std::string m_log;
    int m_turn = 1;
    bool m_battle_over = false;

    bool m_fire_burns = false;
    int m_fire_duration = 0;

    int m_equip_slot = 0;
    int m_equip_armor_idx = 0;
    int m_equip_weapon_idx = 0;
    int m_workbench_weapon_idx = 0;

    std::string m_post_battle_log;
    std::function<void()> m_exit_loop;
};

}  // namespace dc

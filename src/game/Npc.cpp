#include "game/Npc.h"

namespace dc {

Npc::Npc(std::string name, std::vector<std::string> sprite,
         ftxui::Color primary, ftxui::Color secondary)
    : m_name(std::move(name)),
      m_sprite(std::move(sprite)),
      m_primary(primary),
      m_secondary(secondary) {}

const std::string& Npc::name() const { return m_name; }
const std::vector<std::string>& Npc::sprite() const { return m_sprite; }
ftxui::Color Npc::primaryColor() const { return m_primary; }
ftxui::Color Npc::secondaryColor() const { return m_secondary; }

FarrierNpc::FarrierNpc()
    : Npc(
          "Farrier",
          {
              "....######....",
              "...########...",
              "..##.@@.@.##..",
              "..##@@@@@@##..",
              "..##########..",
              "..#.######.#..",
              "..##########..",
              "...##....##...",
          },
          ftxui::Color::RGB(210, 105, 30),
          ftxui::Color::RGB(255, 220, 100)) {}

WizardNpc::WizardNpc()
    : Npc(
          "Wizard",
          {
              "....######....",
              "...########...",
              "..##########..",
              "...##.@@.##...",
              "...#.@@@@.#...",
              "..##@@@@@@##..",
              "..##########..",
              "...##....##...",
          },
          ftxui::Color::RGB(128, 0, 200),
          ftxui::Color::RGB(80, 200, 255)) {}

}  // namespace dc

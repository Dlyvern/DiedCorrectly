#pragma once

#include <string>
#include <vector>

#include <ftxui/dom/elements.hpp>

namespace dc {

class Npc {
 public:
    Npc(std::string name, std::vector<std::string> sprite,
        ftxui::Color primary, ftxui::Color secondary);
    virtual ~Npc() = default;

    const std::string& name() const;
    const std::vector<std::string>& sprite() const;
    ftxui::Color primaryColor() const;
    ftxui::Color secondaryColor() const;

 protected:
    std::string m_name;
    std::vector<std::string> m_sprite;
    ftxui::Color m_primary;
    ftxui::Color m_secondary;
};

class FarrierNpc final : public Npc {
 public:
    FarrierNpc();
};

class WizardNpc final : public Npc {
 public:
    WizardNpc();
};

}  // namespace dc

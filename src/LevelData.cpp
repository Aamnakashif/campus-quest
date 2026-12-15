// LevelData.cpp
#include "LevelData.h"
#include "CampusMap.h"
#include "QuestItem.h"
#include "RandomSpawnManager.h"
#include "TimeBonus.h"

namespace LevelData {

std::vector<std::unique_ptr<Collectible>> makeDefaultCollectibles(const CampusMap& map) {
    std::vector<std::unique_ptr<Collectible>> items;
    RandomSpawnManager spawns;
    const std::vector<sf::Vector2f> locations =
        spawns.chooseLocations(map, 8, PLAYER_START, 260.f);

    // Four randomized time bonuses. They are required objectives, but remain
    // separate from the four NPC quest objectives in the HUD.
    auto campusKey = std::make_unique<TimeBonus>(
        "Campus Key", locations[0], 15.f, true);
    campusKey->setSprite("items_gear", sf::IntRect(0, 0, 250, 260));
    items.push_back(std::move(campusKey));

    auto usbDrive = std::make_unique<TimeBonus>(
        "USB Drive", locations[1], 15.f, true);
    usbDrive->setSprite("items_gear", sf::IntRect(330, 350, 230, 260));
    items.push_back(std::move(usbDrive));

    auto goldenWatch = std::make_unique<TimeBonus>(
        "Golden Watch", locations[2], 15.f, true);
    goldenWatch->setSprite("items_gear", sf::IntRect(711, 364, 144, 245));
    items.push_back(std::move(goldenWatch));

    auto timeCrystal = std::make_unique<TimeBonus>(
        "Time Crystal", locations[3], 15.f, true);
    timeCrystal->setSprite("items_gear", sf::IntRect(1023, 29, 187, 205));
    items.push_back(std::move(timeCrystal));

    // Four locked story items. QuestManager/NPC activates each one after the
    // corresponding automatic conversation.
    auto dmm = std::make_unique<QuestItem>(
        "Digital Multimeter (DMM)", locations[4], 0, 25);
    dmm->setSprite("items_gear", sf::IntRect(664, 0, 249, 259));
    items.push_back(std::move(dmm));

    auto idCard = std::make_unique<QuestItem>(
        "University ID Card", locations[5], 1, 20);
    idCard->setSprite("items_gear", sf::IntRect(330, 0, 230, 260));
    items.push_back(std::move(idCard));

    auto projectChip = std::make_unique<QuestItem>(
        "Project Chip", locations[6], 2, 25);
    projectChip->setSprite("items_tools", sf::IntRect(666, 420, 215, 152));
    items.push_back(std::move(projectChip));

    auto researchScroll = std::make_unique<QuestItem>(
        "Research Scroll", locations[7], 3, 20);
    researchScroll->setSprite("items_tools", sf::IntRect(1, 21, 218, 227));
    items.push_back(std::move(researchScroll));

    return items;
}

}  // namespace LevelData

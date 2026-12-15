// LevelData.h
// Data for the COMSATS level: where the player starts and where every item is placed.
// Keeping this in one place makes it easy to change the level without touching the classes.
#pragma once
#include <memory>
#include <vector>
#include <SFML/System/Vector2.hpp>
#include "Collectible.h"

class CampusMap;

namespace LevelData {
    constexpr float ROUND_SECONDS = 60.f;
    const sf::Vector2f PLAYER_START(2220.f, 750.f);

    // Creates exactly four required time bonuses and four locked quest items.
    // Locations are randomized from the finalized campus spawn pool each round.
    std::vector<std::unique_ptr<Collectible>> makeDefaultCollectibles(const CampusMap& map);
}

// RandomSpawnManager.h
// Selects safe, reachable collectible locations from the finalized campus map.
#pragma once
#include <random>
#include <vector>
#include <SFML/System/Vector2.hpp>

class CampusMap;

class RandomSpawnManager {
public:
    RandomSpawnManager();

    // The fixed list of hand-placed spots collectibles may use (the map keeps trees away from them).
    static const std::vector<sf::Vector2f>& candidatePool();

    std::vector<sf::Vector2f> chooseLocations(const CampusMap& map, std::size_t count,
                                              sf::Vector2f avoidPosition,
                                              float avoidRadius,
                                              float separation = 82.f,
                                              float itemRadius = 18.f);

private:
    std::mt19937 engine_;
};

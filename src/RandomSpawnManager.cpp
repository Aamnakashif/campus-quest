// RandomSpawnManager.cpp
#include "RandomSpawnManager.h"
#include "CampusMap.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <stdexcept>

namespace {
const std::vector<sf::Vector2f>& spawnPool() {
    static const std::vector<sf::Vector2f> pool = {
        {2050.f, 620.f}, {1840.f, 530.f}, {1510.f, 760.f}, {1530.f, 1175.f},
        {1350.f, 740.f}, {1160.f, 1180.f}, {760.f, 1180.f}, {520.f, 760.f},
        {315.f, 790.f},  {500.f, 520.f},  {760.f, 640.f},  {950.f, 760.f},
        {1250.f, 520.f}, {1450.f, 500.f}, {600.f, 1215.f}, {220.f, 850.f},
        {400.f, 1050.f}, {1800.f, 1000.f}, {2100.f, 1000.f}, {900.f, 1200.f},
        {1250.f, 1200.f}, {1630.f, 930.f}, {700.f, 520.f}, {1080.f, 520.f}
    };
    return pool;
}

}  // namespace

const std::vector<sf::Vector2f>& RandomSpawnManager::candidatePool() { return spawnPool(); }

namespace {
float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
}

RandomSpawnManager::RandomSpawnManager() {
    std::random_device device;
    const auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    const std::uint32_t timeSeed = static_cast<std::uint32_t>(now);
    std::seed_seq seed{device(), device(), timeSeed, timeSeed ^ 0x9e3779b9u};
    engine_.seed(seed);
}

std::vector<sf::Vector2f> RandomSpawnManager::chooseLocations(
    const CampusMap& map, std::size_t count, sf::Vector2f avoidPosition,
    float avoidRadius, float separation, float itemRadius) {
    std::vector<sf::Vector2f> candidates;
    for (const sf::Vector2f& position : spawnPool()) {
        if (distanceBetween(position, avoidPosition) < avoidRadius) continue;
        const sf::FloatRect itemBounds(position.x - itemRadius, position.y - itemRadius,
                                       itemRadius * 2.f, itemRadius * 2.f);
        if (map.isWalkable(itemBounds)) {
            candidates.push_back(position);
        }
    }
    std::shuffle(candidates.begin(), candidates.end(), engine_);

    std::vector<sf::Vector2f> selected;
    for (const sf::Vector2f& candidate : candidates) {
        bool separated = true;
        for (const sf::Vector2f& chosen : selected) {
            if (distanceBetween(candidate, chosen) < separation) {
                separated = false;
                break;
            }
        }
        if (separated) {
            selected.push_back(candidate);
            if (selected.size() == count) return selected;
        }
    }

    // The pool is deliberately generous. This fallback only relaxes spacing,
    // never walkability or the start-position exclusion.
    for (const sf::Vector2f& candidate : candidates) {
        if (std::find(selected.begin(), selected.end(), candidate) == selected.end()) {
            selected.push_back(candidate);
            if (selected.size() == count) return selected;
        }
    }
    throw std::runtime_error("RandomSpawnManager: not enough valid campus spawn locations");
}

// Area.cpp
#include "Area.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace {
bool contains(const sf::FloatRect& outer, const sf::FloatRect& inner) {
    return inner.left >= outer.left && inner.top >= outer.top &&
           inner.left + inner.width <= outer.left + outer.width &&
           inner.top + inner.height <= outer.top + outer.height;
}
}  // namespace

Area::Area(std::string id, std::string displayName, CampusMap map)
    : id_(std::move(id)), name_(std::move(displayName)), map_(std::move(map)) {
    if (id_.empty()) {
        throw std::invalid_argument("Area: id must not be empty");
    }
}

void Area::addDoor(Door door) {
    const bool duplicate = std::any_of(doors_.begin(), doors_.end(),
                                       [&](const Door& d) { return d.getId() == door.getId(); });
    if (duplicate) {
        throw std::invalid_argument("Area " + id_ + ": duplicate door id " + door.getId());
    }
    if (!contains(map_.getBounds(), door.getTrigger())) {
        throw std::invalid_argument("Area " + id_ + ": door " + door.getId() + " is outside the area");
    }
    doors_.push_back(std::move(door));
}

const Door* Area::findDoorAt(const sf::FloatRect& body) const {
    for (const Door& door : doors_) {
        if (door.isTriggeredBy(body)) {
            return &door;
        }
    }
    return nullptr;
}

void Area::addSpawnPoint(const std::string& spawnId, sf::Vector2f position) {
    if (spawnId.empty() || spawns_.count(spawnId) != 0) {
        throw std::invalid_argument("Area " + id_ + ": spawn id is empty or already used: " + spawnId);
    }
    const sf::FloatRect b = map_.getBounds();
    if (position.x < b.left || position.y < b.top || position.x > b.left + b.width || position.y > b.top + b.height) {
        throw std::invalid_argument("Area " + id_ + ": spawn point " + spawnId + " is outside the area");
    }
    spawns_[spawnId] = position;
}

bool Area::hasSpawnPoint(const std::string& spawnId) const {
    return spawns_.count(spawnId) != 0;
}

sf::Vector2f Area::getSpawnPoint(const std::string& spawnId) const {
    const auto it = spawns_.find(spawnId);
    if (it == spawns_.end()) {
        throw std::out_of_range("Area " + id_ + ": no spawn point " + spawnId);
    }
    return it->second;
}

bool Area::isSpawnWalkable(const std::string& spawnId, float hitboxWidth, float hitboxHeight) const {
    const sf::Vector2f p = getSpawnPoint(spawnId);
    return map_.isWalkable(sf::FloatRect(p.x - hitboxWidth / 2.f, p.y - hitboxHeight / 2.f, hitboxWidth, hitboxHeight));
}

std::vector<std::string> checkDoorLinks(const std::vector<Area>& areas, float hitboxWidth, float hitboxHeight) {
    std::vector<std::string> problems;
    for (const Area& area : areas) {
        for (const Door& door : area.getDoors()) {
            const std::string where = "Door " + area.getId() + "/" + door.getId();
            const auto target = std::find_if(areas.begin(), areas.end(),
                                             [&](const Area& a) { return a.getId() == door.getTargetAreaId(); });
            if (target == areas.end()) {
                problems.push_back(where + ": unknown target area '" + door.getTargetAreaId() + "'");
            } else if (!target->hasSpawnPoint(door.getTargetSpawnId())) {
                problems.push_back(where + ": area '" + target->getId() + "' has no spawn point '" +
                                   door.getTargetSpawnId() + "'");
            } else if (!target->isSpawnWalkable(door.getTargetSpawnId(), hitboxWidth, hitboxHeight)) {
                problems.push_back(where + ": spawn point '" + door.getTargetSpawnId() + "' is inside a wall");
            }
        }
    }
    return problems;
}

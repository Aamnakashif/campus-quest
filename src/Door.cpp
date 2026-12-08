// Door.cpp
#include "Door.h"
#include <stdexcept>
#include <utility>

Door::Door(std::string id, sf::FloatRect trigger, std::string targetAreaId, std::string targetSpawnId,
           std::string prompt)
    : id_(std::move(id)),
      trigger_(trigger),
      targetAreaId_(std::move(targetAreaId)),
      targetSpawnId_(std::move(targetSpawnId)),
      prompt_(std::move(prompt)) {
    if (id_.empty() || targetAreaId_.empty() || targetSpawnId_.empty()) {
        throw std::invalid_argument("Door: id, target area and target spawn must not be empty");
    }
    if (trigger_.width <= 0.f || trigger_.height <= 0.f) {
        throw std::invalid_argument("Door: trigger zone must have a positive size");
    }
}

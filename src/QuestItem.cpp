// QuestItem.cpp
#include "QuestItem.h"
#include <stdexcept>
#include <utility>

QuestItem::QuestItem(std::string name, sf::Vector2f position, int questId, int points)
    : Collectible(std::move(name), position),
      questId_(questId),
      points_(points) {
    if (questId_ < 0) {
        throw std::invalid_argument("QuestItem: quest id must not be negative");
    }
    if (points_ <= 0) {
        throw std::invalid_argument("QuestItem: points must be positive");
    }
    setAvailable(false);
}

void QuestItem::applyEffect(IGameContext& context) {
    context.addScore(points_);
    context.showMessage(getName() + " recovered!  +" + std::to_string(points_) + " points");
}

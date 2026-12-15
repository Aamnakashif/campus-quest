// TimeBonus.cpp
#include "TimeBonus.h"
#include <stdexcept>
#include <utility>

TimeBonus::TimeBonus(std::string name, sf::Vector2f position, float seconds, bool required)
    : Collectible(std::move(name), position),
      seconds_(seconds),
      required_(required) {
    if (seconds_ <= 0.f) {
        throw std::invalid_argument("TimeBonus: seconds must be positive");
    }
}

void TimeBonus::applyEffect(IGameContext& context) {
    context.addTime(seconds_);
    context.showMessage(getName() + " +" + std::to_string(static_cast<int>(seconds_)) + " seconds");
}

void TimeBonus::draw(sf::RenderTarget& target, const AssetManager* assets) const {
    if (isCollected()) {
        return;
    }
    Collectible::draw(target, assets);

    // Extra cyan ring so time bonuses are visually distinct from point items
    const float ringRadius = getRadius() + 7.f;
    sf::CircleShape ring(ringRadius);
    ring.setScale(1.f, 0.55f);
    ring.setOrigin(ringRadius, ringRadius);
    ring.setPosition(getPosition().x, getPosition().y + 8.f);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineColor(getColor());
    ring.setOutlineThickness(2.f);
    target.draw(ring);
}

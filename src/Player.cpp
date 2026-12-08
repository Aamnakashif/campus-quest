// Player.cpp
#include "Player.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Player::Player(sf::Vector2f startPosition, float speed, float hitboxWidth, float hitboxHeight)
    : position_(startPosition),
      speed_(speed),
      width_(hitboxWidth),
      height_(hitboxHeight == 0.f ? hitboxWidth : hitboxHeight),
      sprite_(16.f, 24.f) {
    if (speed_ <= 0.f || width_ <= 0.f || hitboxHeight < 0.f) {
        throw std::invalid_argument("Player: speed and hitbox size must be positive");
    }
    // the drawn figure is never smaller than its feet
    sprite_.x = std::max(sprite_.x, width_);
    sprite_.y = std::max(sprite_.y, height_);
}

sf::FloatRect Player::boundsAt(sf::Vector2f centre) const {
    return sf::FloatRect(centre.x - width_ / 2.f, centre.y - height_ / 2.f, width_, height_);
}

sf::FloatRect Player::getBounds() const {
    return boundsAt(position_);
}

sf::Vector2f Player::getFeetPosition() const {
    return sf::Vector2f(position_.x, position_.y + height_ / 2.f);
}

sf::FloatRect Player::getSpriteBounds() const {
    const sf::Vector2f feet = getFeetPosition();
    // bottom edge of the figure sits exactly on the bottom edge of the hitbox
    return sf::FloatRect(feet.x - sprite_.x / 2.f, feet.y - sprite_.y, sprite_.x, sprite_.y);
}

void Player::setSpeed(float speed) {
    if (speed <= 0.f) {
        throw std::invalid_argument("Player: speed must be positive");
    }
    speed_ = speed;
}

void Player::setSpriteSize(sf::Vector2f size) {
    if (size.x <= 0.f || size.y <= 0.f) {
        throw std::invalid_argument("Player: sprite size must be positive");
    }
    sprite_ = size;
}

void Player::reset(sf::Vector2f position) {
    position_ = position;
}

void Player::move(sf::Vector2f direction, float dt, const CampusMap& map) {
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length == 0.f || dt <= 0.f) {
        return;
    }
    // normalise so moving diagonally is not faster
    const sf::Vector2f step(direction.x / length * speed_ * dt, direction.y / length * speed_ * dt);

    // try X and Y separately, so the player slides along walls
    const sf::Vector2f tryX(position_.x + step.x, position_.y);
    if (map.isWalkable(boundsAt(tryX))) {
        position_ = tryX;
    }
    const sf::Vector2f tryY(position_.x, position_.y + step.y);
    if (map.isWalkable(boundsAt(tryY))) {
        position_ = tryY;
    }
}

void Player::draw(sf::RenderTarget& target) const {
    // Placeholder figure (real sprite comes later): body anchored at the feet, darker lower part
    // marks the feet/hitbox zone. Positions are rounded to whole pixels to avoid shimmer.
    const sf::FloatRect body = getSpriteBounds();
    sf::RectangleShape figure(sf::Vector2f(body.width, body.height));
    figure.setPosition(std::round(body.left), std::round(body.top));
    figure.setFillColor(sf::Color(220, 60, 60));
    figure.setOutlineColor(sf::Color::Black);
    figure.setOutlineThickness(1.f);
    target.draw(figure);

    const sf::FloatRect feet = getBounds();
    sf::RectangleShape legs(sf::Vector2f(feet.width, feet.height));
    legs.setPosition(std::round(feet.left), std::round(feet.top));
    legs.setFillColor(sf::Color(120, 30, 30));
    target.draw(legs);
}

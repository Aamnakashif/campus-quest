// Collectible.cpp
#include "Collectible.h"
#include "AssetManager.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>

Collectible::Collectible(std::string name, sf::Vector2f position, float radius)
    : name_(std::move(name)),
      position_(position),
      radius_(radius),
      collected_(false),
      available_(true),
      animTime_(0.f) {
    if (radius_ <= 0.f) {
        throw std::invalid_argument("Collectible: radius must be positive");
    }
}

void Collectible::setSprite(std::string textureKey, sf::IntRect textureRect) {
    textureKey_ = std::move(textureKey);
    textureRect_ = textureRect;
}

void Collectible::update(float dt) {
    if (!collected_ && dt > 0.f) {
        animTime_ += dt;
    }
}

float Collectible::getBobOffset() const {
    return std::sin(animTime_ * 3.5f + position_.x * 0.05f) * 3.5f;
}

bool Collectible::collect(IGameContext& context) {
    if (collected_ || !available_) {
        return false;          // an item can never give its reward twice
    }
    collected_ = true;
    applyEffect(context);      // polymorphic call: PointItem or TimeBonus behaviour
    return true;
}

sf::FloatRect Collectible::getBounds() const {
    return sf::FloatRect(position_.x - radius_, position_.y - radius_, radius_ * 2.f, radius_ * 2.f);
}

void Collectible::draw(sf::RenderTarget& target, const AssetManager* assets) const {
    if (collected_ || !available_) {
        return;
    }

    // Soft ground highlight ring so collectibles stand out cleanly on lawns and brick roads
    sf::CircleShape halo(radius_ + 4.f);
    halo.setScale(1.f, 0.55f);
    halo.setOrigin(radius_ + 4.f, radius_ + 4.f);
    halo.setPosition(position_.x, position_.y + 8.f);
    sf::Color haloColor = getColor();
    haloColor.a = 95;
    halo.setFillColor(haloColor);
    halo.setOutlineColor(getColor());
    halo.setOutlineThickness(1.5f);
    target.draw(halo);

    const sf::Texture* tex = (assets && !textureKey_.empty()) ? assets->getTexture(textureKey_) : nullptr;
    if (tex) {
        sf::Sprite sprite(*tex);
        if (textureRect_.width > 0 && textureRect_.height > 0) {
            sprite.setTextureRect(textureRect_);
        }
        const sf::FloatRect local = sprite.getLocalBounds();
        const float maxDim = std::max(local.width, local.height);
        if (maxDim > 0.f) {
            const float targetDim = radius_ * 2.1f;
            const float scale = targetDim / maxDim;
            sprite.setScale(scale, scale);
        }
        sprite.setOrigin(local.width / 2.f, local.height / 2.f);
        sprite.setPosition(position_.x, position_.y - 4.f + getBobOffset());
        target.draw(sprite);
        return;
    }

    sf::CircleShape shape(radius_ * 0.7f);
    shape.setOrigin(radius_ * 0.7f, radius_ * 0.7f);
    shape.setPosition(position_.x, position_.y + getBobOffset());
    shape.setFillColor(getColor());
    shape.setOutlineColor(sf::Color::Black);
    shape.setOutlineThickness(2.f);
    target.draw(shape);
}

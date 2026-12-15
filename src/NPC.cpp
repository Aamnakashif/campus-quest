// NPC.cpp
#include "NPC.h"
#include "AssetManager.h"
#include <cmath>
#include <utility>

NPC::NPC(std::string name, sf::Vector2f position, int questId,
         std::string textureKey, sf::IntRect textureRect, float interactionRadius)
    : name_(std::move(name)),
      position_(position),
      questId_(questId),
      textureKey_(std::move(textureKey)),
      textureRect_(textureRect),
      interactionRadius_(interactionRadius),
      completed_(false) {}

void NPC::reset() {
    completed_ = false;
}

bool NPC::tryStartConversation(sf::Vector2f playerPosition, QuestManager& quests) {
    if (completed_ || quests.getState(questId_) != QuestState::NotStarted) {
        return false;
    }
    const float dx = playerPosition.x - position_.x;
    const float dy = playerPosition.y - position_.y;
    if (std::sqrt(dx * dx + dy * dy) > interactionRadius_) {
        return false;
    }
    return quests.activateQuest(questId_);
}

void NPC::draw(sf::RenderTarget& target, const AssetManager* assets,
               const QuestManager& quests) const {
    const QuestState state = quests.getState(questId_);
    sf::CircleShape halo(interactionRadius_ * 0.23f);
    halo.setScale(1.f, 0.45f);
    halo.setOrigin(halo.getRadius(), halo.getRadius());
    halo.setPosition(position_.x, position_.y + 8.f);
    halo.setFillColor(completed_ ? sf::Color(96, 216, 140, 80)
                                 : (state == QuestState::Active
                                        ? sf::Color(88, 214, 246, 100)
                                        : sf::Color(240, 191, 72, 100)));
    halo.setOutlineColor(completed_ ? sf::Color(96, 216, 140)
                                    : sf::Color(240, 191, 72));
    halo.setOutlineThickness(1.5f);
    target.draw(halo);

    const sf::Texture* texture = assets ? assets->getTexture(textureKey_) : nullptr;
    if (!texture) {
        sf::CircleShape fallback(16.f);
        fallback.setOrigin(16.f, 16.f);
        fallback.setPosition(position_.x, position_.y - 24.f);
        fallback.setFillColor(completed_ ? sf::Color(96, 216, 140) : sf::Color(240, 191, 72));
        fallback.setOutlineColor(sf::Color(18, 24, 38));
        fallback.setOutlineThickness(2.f);
        target.draw(fallback);
        return;
    }

    sf::Sprite sprite(*texture);
    if (textureRect_.width > 0 && textureRect_.height > 0) {
        sprite.setTextureRect(textureRect_);
    }
    const sf::FloatRect local = sprite.getLocalBounds();
    if (local.width <= 0.f || local.height <= 0.f) return;
    const float scale = 52.f / local.height;
    sprite.setScale(scale, scale);
    sprite.setOrigin(local.left + local.width / 2.f, local.top + local.height);
    sprite.setPosition(position_.x, position_.y);
    target.draw(sprite);
}

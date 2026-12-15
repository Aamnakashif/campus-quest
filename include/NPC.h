// NPC.h
// A lightweight campus character that automatically starts one quest nearby.
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "QuestManager.h"

class AssetManager;

class NPC {
public:
    NPC(std::string name, sf::Vector2f position, int questId,
        std::string textureKey, sf::IntRect textureRect, float interactionRadius = 78.f);

    void reset();
    bool tryStartConversation(sf::Vector2f playerPosition, QuestManager& quests);
    void markCompleted() { completed_ = true; }
    void draw(sf::RenderTarget& target, const AssetManager* assets,
              const QuestManager& quests) const;

    const std::string& getName() const { return name_; }
    sf::Vector2f getPosition() const { return position_; }
    int getQuestId() const { return questId_; }
    float getInteractionRadius() const { return interactionRadius_; }
    bool isCompleted() const { return completed_; }

private:
    std::string name_;
    sf::Vector2f position_;
    int questId_;
    std::string textureKey_;
    sf::IntRect textureRect_;
    float interactionRadius_;
    bool completed_;
};

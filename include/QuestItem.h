// QuestItem.h
// A required collectible that is locked until its NPC quest is activated.
#pragma once
#include "Collectible.h"

class QuestItem : public Collectible {
public:
    QuestItem(std::string name, sf::Vector2f position, int questId, int points);

    bool isRequired() const override { return true; }
    bool isQuestItem() const override { return true; }
    int getQuestId() const override { return questId_; }
    int getPoints() const { return points_; }

protected:
    void applyEffect(IGameContext& context) override;
    sf::Color getColor() const override { return sf::Color(255, 170, 70); }

private:
    int questId_;
    int points_;
};

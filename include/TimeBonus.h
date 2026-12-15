// TimeBonus.h
// A special collectible that adds seconds to the timer. Inherits from Collectible.
#pragma once
#include "Collectible.h"

class TimeBonus : public Collectible {
public:
    // Throws std::invalid_argument if seconds <= 0.
    // Required bonuses participate in the eight-objective round; the default
    // remains optional for backwards-compatible standalone unit tests.
    TimeBonus(std::string name, sf::Vector2f position, float seconds, bool required = false);

    bool isRequired() const override { return required_; }
    bool isTimeBonus() const override { return true; }
    float getSeconds() const { return seconds_; }

    void draw(sf::RenderTarget& target, const AssetManager* assets = nullptr) const override;

protected:
    void applyEffect(IGameContext& context) override;
    sf::Color getColor() const override { return sf::Color(80, 200, 255); }  // cyan

private:
    float seconds_;
    bool required_;
};

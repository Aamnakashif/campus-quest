// Collectible.h
// Abstract base class for everything the player can pick up.
// Demonstrates: abstraction, encapsulation, and the base of the inheritance hierarchy.
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "IGameContext.h"

class AssetManager;

class Collectible {
public:
    Collectible(std::string name, sf::Vector2f position, float radius = 18.f);
    virtual ~Collectible() = default;

    // A collectible is a unique object in the world, so copying is not allowed.
    Collectible(const Collectible&) = delete;
    Collectible& operator=(const Collectible&) = delete;

    // Optional sprite configuration from a loaded texture or sprite sheet.
    void setSprite(std::string textureKey, sf::IntRect textureRect = sf::IntRect());

    // Advances subtle idle bob animation while playing.
    void update(float dt);

    // Marks the item as collected and applies its effect ONCE.
    // Returns true only the first time it is called (Template Method pattern).
    bool collect(IGameContext& context);

    // Draws the item (sprite if loaded, fallback shape otherwise).
    virtual void draw(sf::RenderTarget& target, const AssetManager* assets = nullptr) const;

    // Does the round need this item to be collected to finish? (polymorphic)
    virtual bool isRequired() const = 0;
    // Items can be hidden until their NPC quest is active.
    bool isAvailable() const { return available_; }
    void setAvailable(bool available) { available_ = available; }

    // Lightweight type information keeps Game independent from concrete subclasses.
    virtual bool isQuestItem() const { return false; }
    virtual int getQuestId() const { return -1; }
    virtual bool isTimeBonus() const { return false; }

    // Getters (the data itself is private)
    const std::string& getName() const { return name_; }
    sf::Vector2f getPosition() const { return position_; }
    float getRadius() const { return radius_; }
    bool isCollected() const { return collected_; }
    sf::FloatRect getBounds() const;

protected:
    // What happens when the item is picked up. Each subclass decides.
    virtual void applyEffect(IGameContext& context) = 0;
    // Colour used for glow ring / fallback shape.
    virtual sf::Color getColor() const = 0;

    const std::string& getTextureKey() const { return textureKey_; }
    const sf::IntRect& getTextureRect() const { return textureRect_; }
    float getBobOffset() const;

private:
    std::string name_;
    sf::Vector2f position_;   // centre of the item
    float radius_;
    bool collected_;
    bool available_;
    std::string textureKey_;
    sf::IntRect textureRect_;
    float animTime_;
};

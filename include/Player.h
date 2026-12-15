// Player.h
// The character controlled by the user. Position and speed are private;
// the only way to move is through move(), which checks collisions with the map.
#pragma once
#include <SFML/Graphics.hpp>
#include "CampusMap.h"

class AssetManager;

class Player {
public:
    enum class Facing { Down, Up, Left, Right };

    // The character is always drawn so that the VISIBLE figure is this many world pixels tall,
    // standing or walking, in every direction. (Camera zoom is a separate setting in Game.cpp.)
    static constexpr float TARGET_HEIGHT = 50.f;

    // Smallest rectangle (inside `area`) that contains every non-transparent pixel.
    // Used to measure the real figure so idle and walking frames get exactly the same scale.
    // Returns an empty rect if the area is fully transparent. Needs no window, so it is unit-testable.
    static sf::IntRect opaqueBounds(const sf::Image& image, sf::IntRect area);

    // position = feet-centre of the player. Throws std::invalid_argument for speed <= 0 or size <= 0.
    Player(sf::Vector2f startPosition, float speed = 250.f, float size = 24.f);

    // direction: (-1..1, -1..1). dt: seconds since last frame.
    // Moves each axis separately so the player slides along walls instead of sticking.
    void move(sf::Vector2f direction, float dt, const CampusMap& map);

    void reset(sf::Vector2f position);
    void draw(sf::RenderTarget& target, const AssetManager* assets = nullptr) const;

    sf::Vector2f getPosition() const { return position_; }
    sf::FloatRect getBounds() const;
    float getSpeed() const { return speed_; }
    void setSpeed(float speed);   // throws std::invalid_argument if speed <= 0
    Facing getFacing() const { return facing_; }
    bool isMoving() const { return moving_; }

private:
    sf::FloatRect boundsAt(sf::Vector2f feetCentre) const;

    sf::Vector2f position_;
    float speed_;
    float size_;
    Facing facing_;
    bool moving_;
    float animTimer_;
};

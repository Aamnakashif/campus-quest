// Player.h
// The character controlled by the user. Position and speed are private;
// the only way to move is through move(), which checks collisions with the map.
//
// Collision uses a small FEET hitbox, not the whole figure:
//
//        +------+        <- top of the drawn figure (getSpriteBounds): never collides
//        |      |
//        |      |
//        | +--+ |        <- feet hitbox (getBounds): the only part that collides
//        +-+--+-+        <- bottom of the figure == bottom of the hitbox == getFeetPosition()
//
// getFeetPosition().y is also the depth-sorting key, so the player can walk behind a building
// whose base is above the feet and in front of one whose base is below.
#pragma once
#include <SFML/Graphics.hpp>
#include "CampusMap.h"

class Player {
public:
    // position = centre of the feet hitbox.
    // Throws std::invalid_argument for speed <= 0, hitboxWidth <= 0 or hitboxHeight < 0.
    // hitboxHeight == 0 means "same as the width" (a square hitbox).
    Player(sf::Vector2f startPosition, float speed = 200.f, float hitboxWidth = 24.f, float hitboxHeight = 0.f);

    // direction: (-1..1, -1..1). dt: seconds since last frame.
    // Moves each axis separately so the player slides along walls instead of sticking.
    void move(sf::Vector2f direction, float dt, const CampusMap& map);

    void reset(sf::Vector2f position);
    void draw(sf::RenderTarget& target) const;

    sf::Vector2f getPosition() const { return position_; }      // centre of the feet hitbox
    sf::Vector2f getFeetPosition() const;                        // bottom-centre of the hitbox
    float getSortY() const { return getFeetPosition().y; }       // depth-sorting key
    sf::FloatRect getBounds() const;                             // feet hitbox (collision, pickups)
    sf::FloatRect getSpriteBounds() const;                       // whole drawn figure (rendering only)

    float getSpeed() const { return speed_; }
    void setSpeed(float speed);   // throws std::invalid_argument if speed <= 0
    void setSpriteSize(sf::Vector2f size);   // throws std::invalid_argument if a side <= 0

private:
    sf::FloatRect boundsAt(sf::Vector2f centre) const;

    sf::Vector2f position_;
    float speed_;
    float width_;          // hitbox width
    float height_;         // hitbox height
    sf::Vector2f sprite_;  // drawn figure size (width, height)
};

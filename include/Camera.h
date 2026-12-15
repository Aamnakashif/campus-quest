// Camera.h
// Wraps sf::View to follow the player smoothly, support zoom/pan/overview modes,
// and stay clamped inside the campus bounds.
#pragma once
#include <SFML/Graphics.hpp>

class Camera {
public:
    Camera(sf::Vector2f viewSize, const sf::FloatRect& worldBounds, float lerpSpeed = 8.f);

    // Immediately snaps the camera to target (clamped to world bounds).
    void centerOn(sf::Vector2f target);

    // Smoothly moves the camera toward target (clamped to world bounds).
    void follow(sf::Vector2f target, float dt);

    // Moves camera freely by delta (clamped to world bounds).
    void pan(sf::Vector2f delta);

    void setWorldBounds(const sf::FloatRect& bounds);
    void setViewSize(sf::Vector2f viewSize);
    void setViewport(const sf::FloatRect& viewport);

    // Zoom > 1.0 zooms in (smaller world view); zoom < 1.0 zooms out (wider campus view).
    void setZoom(float zoom);
    void adjustZoom(float factor);
    float getZoom() const { return zoom_; }

    const sf::View& getView() const { return view_; }
    sf::Vector2f getCenter() const { return view_.getCenter(); }
    sf::Vector2f getViewSize() const { return view_.getSize(); }
    sf::Vector2f getBaseViewSize() const { return baseSize_; }

private:
    sf::Vector2f clampCenter(sf::Vector2f desired) const;
    void applyZoom();

    sf::View view_;
    sf::FloatRect worldBounds_;
    sf::Vector2f baseSize_;
    float lerpSpeed_;
    float zoom_;
};

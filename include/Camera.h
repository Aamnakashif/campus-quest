// Camera.h
// Follows a target inside the world with smooth movement. The view is clamped to the world
// bounds and snapped to whole art pixels so pixel art does not shimmer while scrolling.
#pragma once
#include <SFML/Graphics.hpp>

class Camera {
public:
    // viewSize and worldBounds are in world (art) pixels.
    Camera(sf::Vector2f viewSize, const sf::FloatRect& worldBounds, float smoothing = 8.f);

    void setWorldBounds(const sf::FloatRect& worldBounds);   // re-clamps the current position
    void snapTo(sf::Vector2f target);                         // jump instantly (scene start)
    void update(sf::Vector2f target, float dt);               // smooth follow, dt in seconds

    // Screen area the view is drawn into, as fractions of the window (0..1), like sf::View.
    void setViewport(const sf::FloatRect& ratios) { view_.setViewport(ratios); }

    // Applies the camera view; call resetView() before drawing screen-space UI.
    void apply(sf::RenderTarget& target) const { target.setView(view_); }
    static void resetView(sf::RenderTarget& target) { target.setView(target.getDefaultView()); }

    sf::Vector2f getCenter() const { return view_.getCenter(); }
    sf::Vector2f getViewSize() const { return view_.getSize(); }
    sf::FloatRect getVisibleArea() const;
    const sf::View& getView() const { return view_; }

private:
    sf::Vector2f clampCenter(sf::Vector2f center) const;
    void refreshView();

    sf::View view_;
    sf::FloatRect world_;
    sf::Vector2f center_;   // exact (unrounded) centre
    float smoothing_;
};

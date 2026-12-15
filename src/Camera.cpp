// Camera.cpp
#include "Camera.h"
#include <algorithm>

Camera::Camera(sf::Vector2f viewSize, const sf::FloatRect& worldBounds, float lerpSpeed)
    : worldBounds_(worldBounds),
      baseSize_(viewSize),
      lerpSpeed_(lerpSpeed > 0.f ? lerpSpeed : 8.f),
      zoom_(1.f) {
    view_.setSize(viewSize);
    centerOn(sf::Vector2f(worldBounds.left + worldBounds.width / 2.f,
                          worldBounds.top + worldBounds.height / 2.f));
}

void Camera::setWorldBounds(const sf::FloatRect& bounds) {
    worldBounds_ = bounds;
    centerOn(view_.getCenter());
}

void Camera::setViewSize(sf::Vector2f viewSize) {
    baseSize_ = viewSize;
    applyZoom();
}

void Camera::setViewport(const sf::FloatRect& viewport) {
    view_.setViewport(viewport);
}

void Camera::setZoom(float zoom) {
    zoom_ = std::clamp(zoom, 0.42f, 1.85f);
    applyZoom();
}

void Camera::adjustZoom(float factor) {
    setZoom(zoom_ * factor);
}

void Camera::applyZoom() {
    view_.setSize(baseSize_.x / zoom_, baseSize_.y / zoom_);
    centerOn(view_.getCenter());
}

sf::Vector2f Camera::clampCenter(sf::Vector2f desired) const {
    const sf::Vector2f size = view_.getSize();
    const float halfW = size.x / 2.f;
    const float halfH = size.y / 2.f;

    float cx = desired.x;
    if (worldBounds_.width <= size.x) {
        cx = worldBounds_.left + worldBounds_.width / 2.f;
    } else {
        cx = std::clamp(cx, worldBounds_.left + halfW, worldBounds_.left + worldBounds_.width - halfW);
    }

    float cy = desired.y;
    if (worldBounds_.height <= size.y) {
        cy = worldBounds_.top + worldBounds_.height / 2.f;
    } else {
        cy = std::clamp(cy, worldBounds_.top + halfH, worldBounds_.top + worldBounds_.height - halfH);
    }

    return sf::Vector2f(cx, cy);
}

void Camera::centerOn(sf::Vector2f target) {
    view_.setCenter(clampCenter(target));
}

void Camera::follow(sf::Vector2f target, float dt) {
    if (dt <= 0.f) {
        return;
    }
    const float t = std::min(1.f, lerpSpeed_ * dt);
    const sf::Vector2f current = view_.getCenter();
    const sf::Vector2f blended(current.x + (target.x - current.x) * t,
                               current.y + (target.y - current.y) * t);
    view_.setCenter(clampCenter(blended));
}

void Camera::pan(sf::Vector2f delta) {
    centerOn(view_.getCenter() + delta);
}

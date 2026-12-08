// Camera.cpp
#include "Camera.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

Camera::Camera(sf::Vector2f viewSize, const sf::FloatRect& worldBounds, float smoothing)
    : view_(sf::FloatRect(0.f, 0.f, viewSize.x, viewSize.y)),
      world_(worldBounds),
      center_(viewSize.x / 2.f, viewSize.y / 2.f),
      smoothing_(smoothing) {
    if (viewSize.x <= 0.f || viewSize.y <= 0.f || smoothing <= 0.f) {
        throw std::invalid_argument("Camera: view size and smoothing must be positive");
    }
    center_ = clampCenter(center_);
    refreshView();
}

sf::Vector2f Camera::clampCenter(sf::Vector2f c) const {
    const sf::Vector2f half = view_.getSize() / 2.f;
    auto clampAxis = [](float value, float low, float size, float halfView) {
        const float lo = low + halfView;
        const float hi = low + size - halfView;
        if (lo > hi) return low + size / 2.f;   // world smaller than the view: centre it
        return std::clamp(value, lo, hi);
    };
    return sf::Vector2f(clampAxis(c.x, world_.left, world_.width, half.x),
                        clampAxis(c.y, world_.top, world_.height, half.y));
}

void Camera::refreshView() {
    // snap to whole art pixels (the view size is a whole number of pixels)
    view_.setCenter(std::round(center_.x), std::round(center_.y));
}

void Camera::setWorldBounds(const sf::FloatRect& worldBounds) {
    world_ = worldBounds;
    center_ = clampCenter(center_);
    refreshView();
}

void Camera::snapTo(sf::Vector2f target) {
    center_ = clampCenter(target);
    refreshView();
}

void Camera::update(sf::Vector2f target, float dt) {
    if (dt <= 0.f) {
        return;
    }
    // frame-rate independent exponential smoothing
    const float alpha = 1.f - std::exp(-smoothing_ * dt);
    const sf::Vector2f goal = clampCenter(target);
    center_ += (goal - center_) * alpha;
    center_ = clampCenter(center_);
    refreshView();
}

sf::FloatRect Camera::getVisibleArea() const {
    const sf::Vector2f size = view_.getSize();
    const sf::Vector2f c = view_.getCenter();
    return sf::FloatRect(c.x - size.x / 2.f, c.y - size.y / 2.f, size.x, size.y);
}

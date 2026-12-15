// Player.cpp
#include "Player.h"
#include "AssetManager.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <stdexcept>

Player::Player(sf::Vector2f startPosition, float speed, float size)
    : position_(startPosition),
      speed_(speed),
      size_(size),
      facing_(Facing::Down),
      moving_(false),
      animTimer_(0.f) {
    if (speed_ <= 0.f || size_ <= 0.f) {
        throw std::invalid_argument("Player: speed and size must be positive");
    }
}

sf::FloatRect Player::boundsAt(sf::Vector2f feetCentre) const {
    // Feet-based hitbox: full width at the shoes, shorter height so the head can overlap buildings.
    const float footHeight = size_ * 0.6f;
    return sf::FloatRect(feetCentre.x - size_ / 2.f,
                         feetCentre.y - footHeight,
                         size_,
                         footHeight);
}

sf::FloatRect Player::getBounds() const {
    return boundsAt(position_);
}

void Player::setSpeed(float speed) {
    if (speed <= 0.f) {
        throw std::invalid_argument("Player: speed must be positive");
    }
    speed_ = speed;
}

void Player::reset(sf::Vector2f position) {
    position_ = position;
    facing_ = Facing::Down;
    moving_ = false;
    animTimer_ = 0.f;
}

void Player::move(sf::Vector2f direction, float dt, const CampusMap& map) {
    const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length == 0.f || dt <= 0.f) {
        moving_ = false;
        return;
    }

    // Update facing direction based on dominant axis
    if (std::abs(direction.x) >= std::abs(direction.y)) {
        facing_ = (direction.x < 0.f) ? Facing::Left : Facing::Right;
    } else {
        facing_ = (direction.y < 0.f) ? Facing::Up : Facing::Down;
    }

    // normalise so moving diagonally is not faster
    const sf::Vector2f step(direction.x / length * speed_ * dt, direction.y / length * speed_ * dt);
    const sf::Vector2f oldPos = position_;

    // try X and Y separately, so the player slides along walls
    const sf::Vector2f tryX(position_.x + step.x, position_.y);
    if (map.isWalkable(boundsAt(tryX))) {
        position_ = tryX;
    }
    const sf::Vector2f tryY(position_.x, position_.y + step.y);
    if (map.isWalkable(boundsAt(tryY))) {
        position_ = tryY;
    }

    moving_ = (position_.x != oldPos.x || position_.y != oldPos.y);
    if (moving_) {
        animTimer_ += dt;
    }
}

sf::IntRect Player::opaqueBounds(const sf::Image& image, sf::IntRect area) {
    const sf::Vector2u size = image.getSize();
    const int x0 = std::max(0, area.left), y0 = std::max(0, area.top);
    const int x1 = std::min(static_cast<int>(size.x), area.left + area.width);
    const int y1 = std::min(static_cast<int>(size.y), area.top + area.height);
    int minX = x1, minY = y1, maxX = -1, maxY = -1;
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            if (image.getPixel(static_cast<unsigned>(x), static_cast<unsigned>(y)).a > 20) {
                minX = std::min(minX, x); maxX = std::max(maxX, x);
                minY = std::min(minY, y); maxY = std::max(maxY, y);
            }
        }
    }
    if (maxX < minX || maxY < minY) return sf::IntRect(0, 0, 0, 0);
    return sf::IntRect(minX, minY, maxX - minX + 1, maxY - minY + 1);
}

namespace {

// The hero art comes from two different sheets (a big "standing" sheet and a smaller "walking" sheet),
// so the same figure is a different number of texture pixels tall in each. Scaling by the cropped
// rectangle (the old code) made the standing pose about three times larger than the walking pose.
// Instead every frame is measured once (visible pixels only) and scaled so the VISIBLE height
// equals Player::TARGET_HEIGHT. Idle and walking therefore always have the same apparent size.
struct Frame {
    sf::IntRect rect;     // trimmed to the visible pixels
    float scale = 1.f;
};

struct SheetCache {
    sf::Image image;
    bool ready = false;
};

// Measures one group of frames (all frames of one direction/pose). The group shares ONE scale and
// ONE horizontal anchor, so the figure does not wobble sideways while the legs swing.
std::vector<Frame> measureGroup(SheetCache& sheet, const sf::Texture& texture,
                                const std::vector<sf::IntRect>& rects) {
    if (!sheet.ready) {
        sheet.image = texture.copyToImage();
        sheet.ready = true;
    }
    std::vector<Frame> frames;
    int tallest = 1;
    for (const sf::IntRect& r : rects) {
        Frame f;
        f.rect = Player::opaqueBounds(sheet.image, r);
        if (f.rect.width == 0) f.rect = r;             // fully transparent crop: keep the authored one
        tallest = std::max(tallest, f.rect.height);
        frames.push_back(f);
    }
    const float scale = Player::TARGET_HEIGHT / static_cast<float>(tallest);
    for (Frame& f : frames) f.scale = scale;
    return frames;
}

}  // namespace

void Player::draw(sf::RenderTarget& target, const AssetManager* assets) const {
    // Subtle ground shadow beneath the player's feet
    sf::CircleShape shadow(size_ * 0.55f);
    shadow.setScale(1.f, 0.45f);
    shadow.setOrigin(size_ * 0.55f, size_ * 0.55f);
    shadow.setPosition(position_.x, position_.y - 2.f);
    shadow.setFillColor(sf::Color(0, 0, 0, 85));
    target.draw(shadow);

    const sf::Texture* walkTex = assets ? assets->getTexture("hero_walk") : nullptr;
    const sf::Texture* dirsTex = assets ? assets->getTexture("hero_dirs") : nullptr;

    if (walkTex && dirsTex) {
        // Frame rectangles inside the two sprite sheets.
        static const std::vector<sf::IntRect> idleRects = {
            {0, 0, 235, 683},      // 0 down
            {323, 0, 193, 683},    // 1 right (left is the mirror image)
            {945, 0, 233, 683}};   // 2 up
        static const std::vector<sf::IntRect> downRects  = {{2, 0, 96, 228}, {211, 1, 97, 227}, {420, 1, 97, 227}};
        static const std::vector<sf::IntRect> rightRects = {{744, 3, 105, 223}, {952, 3, 97, 225}, {1166, 3, 106, 223}};
        static const std::vector<sf::IntRect> upRects    = {{1, 501, 99, 239}, {206, 501, 99, 240}, {752, 502, 96, 239}, {960, 501, 98, 240}};
        // The second row of the walking sheet (y = 253) is the LEFT row. Its frames do not alternate
        // cleanly between left-facing poses, so the left walk is built from the right-facing row,
        // mirrored. That is guaranteed to face left in every frame and keeps the same stride timing.
        // Set to false to go back to the artwork in the left row.
        constexpr bool kMirrorRightForLeft = true;
        static const std::vector<sf::IntRect> leftRects  = {{742, 253, 102, 224}, {954, 253, 98, 224}, {1167, 253, 102, 224}};

        static SheetCache walkSheet, dirsSheet;
        static const std::vector<Frame> idleFrames  = measureGroup(dirsSheet, *dirsTex, idleRects);
        static const std::vector<Frame> downFrames  = measureGroup(walkSheet, *walkTex, downRects);
        static const std::vector<Frame> rightFrames = measureGroup(walkSheet, *walkTex, rightRects);
        static const std::vector<Frame> upFrames    = measureGroup(walkSheet, *walkTex, upRects);
        static const std::vector<Frame> leftFrames  = measureGroup(walkSheet, *walkTex, leftRects);

        const Frame* frame = nullptr;
        bool flipX = false;
        sf::Sprite sprite;
        if (!moving_) {
            sprite.setTexture(*dirsTex);
            switch (facing_) {
                case Facing::Down:  frame = &idleFrames[0]; break;
                case Facing::Right: frame = &idleFrames[1]; break;
                case Facing::Left:  frame = &idleFrames[1]; flipX = true; break;
                case Facing::Up:    frame = &idleFrames[2]; break;
            }
        } else {
            sprite.setTexture(*walkTex);
            const int tick = static_cast<int>(animTimer_ * 8.f);
            switch (facing_) {
                case Facing::Down:  frame = &downFrames[static_cast<std::size_t>(tick) % downFrames.size()]; break;
                case Facing::Right: frame = &rightFrames[static_cast<std::size_t>(tick) % rightFrames.size()]; break;
                case Facing::Left:
                    if (kMirrorRightForLeft) {
                        frame = &rightFrames[static_cast<std::size_t>(tick) % rightFrames.size()];
                        flipX = true;
                    } else {
                        frame = &leftFrames[static_cast<std::size_t>(tick) % leftFrames.size()];
                    }
                    break;
                case Facing::Up:    frame = &upFrames[static_cast<std::size_t>(tick) % upFrames.size()]; break;
            }
        }

        sprite.setTextureRect(frame->rect);
        sprite.setOrigin(frame->rect.width / 2.f, static_cast<float>(frame->rect.height));
        sprite.setScale(flipX ? -frame->scale : frame->scale, frame->scale);
        sprite.setPosition(std::round(position_.x), std::round(position_.y));
        target.draw(sprite);
        return;
    }

    // Fallback shape if textures are not loaded
    sf::RectangleShape body(sf::Vector2f(size_, size_));
    body.setOrigin(size_ / 2.f, size_);
    body.setPosition(position_);
    body.setFillColor(sf::Color(220, 60, 60));
    body.setOutlineColor(sf::Color::Black);
    body.setOutlineThickness(2.f);
    target.draw(body);
}

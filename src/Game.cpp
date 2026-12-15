// Game.cpp
#include "Game.h"
#include "LevelData.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

namespace {

// ---------------------------------------------------------------- UI theme
const sf::Color kGold(240, 191, 72);
const sf::Color kGoldSoft(255, 223, 130);
const sf::Color kText(238, 243, 252);
const sf::Color kMuted(166, 181, 204);
const sf::Color kDim(124, 139, 164);
const sf::Color kGreen(96, 216, 140);
const sf::Color kCyan(88, 214, 246);
const sf::Color kRed(255, 104, 104);
constexpr float kExplorerZoom = 1.3f;

// Shared clickable areas (window pixels). Used by both rendering and input.
const sf::FloatRect kMenuStart(495.f, 372.f, 290.f, 58.f);
const sf::FloatRect kMenuHow(495.f, 444.f, 290.f, 58.f);
const sf::FloatRect kMenuQuit(495.f, 516.f, 290.f, 58.f);
const sf::FloatRect kRulesPanel(250.f, 70.f, 780.f, 580.f);
const sf::FloatRect kRulesClose(550.f, 570.f, 180.f, 50.f);

// Top-bar clickable camera mode buttons
const sf::FloatRect kCamBtn1(186.f, 15.f, 92.f, 34.f);
const sf::FloatRect kCamBtn2(284.f, 15.f, 104.f, 34.f);
const sf::FloatRect kCamBtn3(394.f, 15.f, 104.f, 34.f);

const sf::FloatRect kPausePanel(370.f, 160.f, 540.f, 400.f);
const sf::FloatRect kPauseResume(400.f, 396.f, 220.f, 56.f);
const sf::FloatRect kPauseMenu(660.f, 396.f, 220.f, 56.f);

const sf::FloatRect kResultsPanel(330.f, 70.f, 620.f, 580.f);
const sf::FloatRect kResultsAgain(368.f, 520.f, 260.f, 56.f);
const sf::FloatRect kResultsMenu(652.f, 520.f, 260.f, 56.f);

const sf::FloatRect kInspectPanel(210.f, 94.f, 860.f, 552.f);
const sf::FloatRect kInspectPrev(246.f, 582.f, 140.f, 42.f);
const sf::FloatRect kInspectNext(400.f, 582.f, 140.f, 42.f);
const sf::FloatRect kInspectClose(894.f, 582.f, 140.f, 42.f);

constexpr float kPi = 3.14159265f;

bool loadFontFromKnownLocations(sf::Font& font) {
    const char* candidates[] = {
        "assets/fonts/font.ttf",
        "../assets/fonts/font.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/Library/Fonts/Arial.ttf",
    };
    for (const char* path : candidates) {
        if (!std::filesystem::exists(path)) {
            continue;
        }
        if (font.loadFromFile(path)) {
            return true;
        }
    }
    return false;
}

enum class Align { Left, Center, Right };

// All text in this file is UTF-8 (middle dots, dashes, check marks). sf::Text(std::string) would
// read it as the Windows ANSI code page and show "Â·" - fromUtf8 fixes that everywhere.
sf::String U(const std::string& text) { return sf::String::fromUtf8(text.begin(), text.end()); }

void drawTextAt(sf::RenderTarget& target, const sf::Font& font, const std::string& text,
                unsigned size, float x, float y, sf::Color color, Align align = Align::Left,
                float outline = 0.f, sf::Color outlineColor = sf::Color(10, 16, 28)) {
    sf::Text t(U(text), font, size);
    t.setFillColor(color);
    if (outline > 0.f) {
        t.setOutlineColor(outlineColor);
        t.setOutlineThickness(outline);
    }
    const sf::FloatRect b = t.getLocalBounds();
    float originX = b.left;
    if (align == Align::Center) {
        originX = b.left + b.width / 2.f;
    } else if (align == Align::Right) {
        originX = b.left + b.width;
    }
    t.setOrigin(originX, b.top);
    t.setPosition(x, y);
    target.draw(t);
}

void drawTextInRect(sf::RenderTarget& target, const sf::Font& font, const std::string& text,
                    unsigned size, const sf::FloatRect& rect, sf::Color color) {
    sf::Text t(U(text), font, size);
    t.setFillColor(color);
    const sf::FloatRect b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    t.setPosition(rect.left + rect.width / 2.f, rect.top + rect.height / 2.f - 1.f);
    target.draw(t);
}

// Wraps long description text neatly inside maxWidth.
std::string wrapText(const sf::Font& font, const std::string& input, unsigned size, float maxWidth) {
    std::string out;
    std::string line;
    std::string word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string test = line.empty() ? word : (line + " " + word);
        sf::Text measure(U(test), font, size);
        if (!line.empty() && measure.getLocalBounds().width > maxWidth) {
            out += line + "\n";
            line = word;
        } else {
            line = test;
        }
        word.clear();
    };
    for (char c : input) {
        if (c == ' ' || c == '\n') {
            flushWord();
            if (c == '\n') {
                out += line + "\n";
                line.clear();
            }
        } else {
            word += c;
        }
    }
    flushWord();
    if (!line.empty()) out += line;
    return out;
}

void drawRoundedRect(sf::RenderTarget& target, const sf::FloatRect& rect, float radius,
                     sf::Color fill, sf::Color outline = sf::Color::Transparent,
                     float outlineThickness = 0.f) {
    const float maxRadius = std::min(rect.width, rect.height) * 0.5f;
    radius = std::max(0.f, std::min(radius, maxRadius));

    if (radius <= 0.5f) {
        sf::RectangleShape shape(sf::Vector2f(rect.width, rect.height));
        shape.setPosition(rect.left, rect.top);
        shape.setFillColor(fill);
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
        target.draw(shape);
        return;
    }

    const int segments = 10;
    sf::ConvexShape shape;
    shape.setPointCount(static_cast<std::size_t>(4 * segments));

    const float cx[4] = {rect.left + radius, rect.left + rect.width - radius,
                         rect.left + rect.width - radius, rect.left + radius};
    const float cy[4] = {rect.top + radius, rect.top + radius,
                         rect.top + rect.height - radius, rect.top + rect.height - radius};
    const float startAngle[4] = {180.f, 270.f, 0.f, 90.f};

    int index = 0;
    for (int corner = 0; corner < 4; ++corner) {
        for (int i = 0; i < segments; ++i) {
            const float angle = (startAngle[corner] + 90.f * static_cast<float>(i) / segments) * kPi / 180.f;
            shape.setPoint(static_cast<std::size_t>(index++),
                           sf::Vector2f(cx[corner] + radius * std::cos(angle),
                                        cy[corner] + radius * std::sin(angle)));
        }
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);
    target.draw(shape);
}

void drawShadow(sf::RenderTarget& target, const sf::FloatRect& rect, float radius, float offsetY = 8.f,
                sf::Uint8 alpha = 95) {
    drawRoundedRect(target, sf::FloatRect(rect.left, rect.top + offsetY, rect.width, rect.height),
                    radius, sf::Color(0, 0, 0, alpha));
}

void drawVerticalGradient(sf::RenderTarget& target, const sf::FloatRect& rect,
                          sf::Color top, sf::Color bottom) {
    sf::VertexArray quad(sf::Quads, 4);
    quad[0].position = sf::Vector2f(rect.left, rect.top);
    quad[1].position = sf::Vector2f(rect.left + rect.width, rect.top);
    quad[2].position = sf::Vector2f(rect.left + rect.width, rect.top + rect.height);
    quad[3].position = sf::Vector2f(rect.left, rect.top + rect.height);
    quad[0].color = top;
    quad[1].color = top;
    quad[2].color = bottom;
    quad[3].color = bottom;
    target.draw(quad);
}

void drawHorizontalGradient(sf::RenderTarget& target, const sf::FloatRect& rect,
                            sf::Color left, sf::Color right) {
    sf::VertexArray quad(sf::Quads, 4);
    quad[0].position = sf::Vector2f(rect.left, rect.top);
    quad[1].position = sf::Vector2f(rect.left + rect.width, rect.top);
    quad[2].position = sf::Vector2f(rect.left + rect.width, rect.top + rect.height);
    quad[3].position = sf::Vector2f(rect.left, rect.top + rect.height);
    quad[0].color = left;
    quad[1].color = right;
    quad[2].color = right;
    quad[3].color = left;
    target.draw(quad);
}

std::string formatClock(float seconds) {
    const int total = std::max(0, static_cast<int>(std::ceil(seconds)));
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%d:%02d", total / 60, total % 60);
    return std::string(buffer);
}

struct RenderItem {
    enum class Kind { Prop, Collectible, NPC, Player };
    float sortY;
    Kind kind;
    std::size_t index;
};

sf::FloatRect letterboxViewport(sf::Vector2u windowSize, float targetW, float targetH) {
    if (windowSize.x == 0 || windowSize.y == 0) return sf::FloatRect(0.f, 0.f, 1.f, 1.f);
    const float winRatio = static_cast<float>(windowSize.x) / static_cast<float>(windowSize.y);
    const float viewRatio = targetW / targetH;
    if (winRatio > viewRatio) {
        const float w = viewRatio / winRatio;
        return sf::FloatRect((1.f - w) * 0.5f, 0.f, w, 1.f);
    }
    const float h = winRatio / viewRatio;
    return sf::FloatRect(0.f, (1.f - h) * 0.5f, 1.f, h);
}

std::vector<NPC> makeDefaultNPCs() {
    // Each quest NPC uses one unique character crop from the NPC pair sprite sheets.
    return {
        NPC("Ayesha — EE Student", sf::Vector2f(1475.f, 1135.f), 0,
            "npc_pair_1", sf::IntRect(0, 1, 216, 643)),
        NPC("Hamza — Photo Chowk Student", sf::Vector2f(1570.f, 760.f), 1,
            "npc_pair_2", sf::IntRect(0, 3, 230, 643)),
        NPC("Sara — Physics Project Student", sf::Vector2f(1080.f, 1180.f), 2,
            "npc_pair_3", sf::IntRect(0, 12, 212, 643)),
        NPC("Bilal — Library Student", sf::Vector2f(425.f, 725.f), 3,
            "npc_pair_4", sf::IntRect(958, 0, 213, 643))
    };
}

}  // namespace

Game::Game()
    : window_(sf::VideoMode::getDesktopMode(), "Campus Quest", sf::Style::Fullscreen),
      uiView_(sf::FloatRect(0.f, 0.f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT))),
      state_(GameState::Menu),
      cameraMode_(CameraMode::Follow),
      map_(CampusMap::createDefaultCampus()),
      camera_(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT) - HUD_HEIGHT),
              map_.getBounds(), 9.f),
      player_(LevelData::PLAYER_START),
      scoreManager_("best_score.txt"),
      questManager_(),
      npcs_(makeDefaultNPCs()),
      timeRemaining_(LevelData::ROUND_SECONDS),
      requiredFound_(0),
      requiredTotal_(0),
      bonusFound_(0),
      questCompleted_(0),
      messageTimer_(0.f),
      dialogueTimer_(0.f),
      nearbyBuilding_(nullptr),
      inspectedBuilding_(nullptr),
      inspectorIndex_(0) {
    if (!loadFontFromKnownLocations(font_)) {
        throw std::runtime_error("Could not load a font. Put a .ttf file at assets/fonts/font.ttf");
    }
    window_.setFramerateLimit(60);

    // Reserve top HUD_HEIGHT px of the virtual 1280x720 canvas so the HUD bar never covers the campus map
    const sf::FloatRect vp = letterboxViewport(window_.getSize(), static_cast<float>(WINDOW_WIDTH),
                                               static_cast<float>(WINDOW_HEIGHT));
    uiView_.setViewport(vp);
    const float hudFrac = HUD_HEIGHT / static_cast<float>(WINDOW_HEIGHT);
    camera_.setViewport(sf::FloatRect(vp.left, vp.top + vp.height * hudFrac,
                                      vp.width, vp.height * (1.f - hudFrac)));
    camera_.setZoom(kExplorerZoom);
    camera_.centerOn(player_.getPosition());

    const int missingAssets = assets_.loadCampusAssets();


    scoreManager_.loadBestScore();
    if (!scoreManager_.getLastError().empty()) {
        showMessage("Warning: " + scoreManager_.getLastError());
    } else if (missingAssets > 0) {
        showMessage("Notice: " + std::to_string(missingAssets) + " sprite(s) using fallback shapes");
    }
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);
        processEvents();
        update(dt);
        render();
    }
}

void Game::setCameraMode(CameraMode mode) {
    cameraMode_ = mode;
    const sf::FloatRect world = map_.getBounds();
    const sf::Vector2f base = camera_.getBaseViewSize();
    if (mode == CameraMode::Follow) {
        camera_.setZoom(kExplorerZoom);
        camera_.centerOn(player_.getPosition());
        showMessage("Camera: Explorer Follow (closer view, scroll to zoom)");
    } else if (mode == CameraMode::BirdsEye) {
        const float fitZoom = std::min(base.x / world.width, base.y / world.height);
        camera_.setZoom(fitZoom);
        camera_.centerOn(sf::Vector2f(world.left + world.width / 2.f, world.top + world.height / 2.f));
        showMessage("Camera: Bird's-Eye Campus Overview");
    } else {
        camera_.setZoom(1.12f);
        const auto& buildings = map_.getBuildings();
        if (!buildings.empty()) {
            inspectorIndex_ = inspectorIndex_ % buildings.size();
            camera_.centerOn(buildings[inspectorIndex_].focusPoint);
            showMessage("Inspector Camera: " + buildings[inspectorIndex_].name + " (Tab/Arrows)");
        }
    }
}

void Game::cycleInspectBuilding(int delta) {
    const auto& buildings = map_.getBuildings();
    if (buildings.empty()) return;
    const int n = static_cast<int>(buildings.size());
    inspectorIndex_ = static_cast<std::size_t>((static_cast<int>(inspectorIndex_) + delta % n + n) % n);
    if (inspectedBuilding_ != nullptr) {
        inspectedBuilding_ = &buildings[inspectorIndex_];
    }
    if (cameraMode_ == CameraMode::Inspector) {
        camera_.centerOn(buildings[inspectorIndex_].focusPoint);
        showMessage("Inspecting: " + buildings[inspectorIndex_].name);
    }
}

void Game::processEvents() {
    sf::Event event;
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
            return;
        }
        if (event.type == sf::Event::LostFocus && state_ == GameState::Playing) {
            state_ = GameState::Paused;
            continue;
        }
        if (event.type == sf::Event::MouseWheelScrolled && state_ == GameState::Playing && !inspectedBuilding_) {
            if (event.mouseWheelScroll.delta > 0.f) {
                camera_.adjustZoom(1.10f);
            } else if (event.mouseWheelScroll.delta < 0.f) {
                camera_.adjustZoom(1.f / 1.10f);
            }
            continue;
        }
        if (event.type == sf::Event::MouseButtonReleased && event.mouseButton.button == sf::Mouse::Left) {
            handleClick(window_.mapPixelToCoords(
                sf::Vector2i(event.mouseButton.x, event.mouseButton.y), uiView_));
            continue;
        }
        if (event.type != sf::Event::KeyPressed) {
            continue;
        }
        const sf::Keyboard::Key key = event.key.code;
        switch (state_) {
            case GameState::Menu:
                if (showRules_) {
                    if (key == sf::Keyboard::Escape || key == sf::Keyboard::Enter || key == sf::Keyboard::H) showRules_ = false;
                } else if (key == sf::Keyboard::Enter) startRound();
                else if (key == sf::Keyboard::H) showRules_ = true;
                else if (key == sf::Keyboard::Escape) window_.close();
                break;
            case GameState::Playing:
                if (inspectedBuilding_) {
                    if (key == sf::Keyboard::E || key == sf::Keyboard::Escape) {
                        inspectedBuilding_ = nullptr;
                    } else if (key == sf::Keyboard::Left || key == sf::Keyboard::A) {
                        cycleInspectBuilding(-1);
                    } else if (key == sf::Keyboard::Right || key == sf::Keyboard::D) {
                        cycleInspectBuilding(1);
                    }
                    break;
                }
                if (key == sf::Keyboard::P || key == sf::Keyboard::Escape) {
                    state_ = GameState::Paused;
                } else if (key == sf::Keyboard::Num1) {
                    setCameraMode(CameraMode::Follow);
                } else if (key == sf::Keyboard::Num2) {
                    setCameraMode(CameraMode::BirdsEye);
                } else if (key == sf::Keyboard::Num3) {
                    setCameraMode(CameraMode::Inspector);
                } else if (key == sf::Keyboard::Tab) {
                    if (cameraMode_ != CameraMode::Inspector) {
                        setCameraMode(CameraMode::Inspector);
                    } else {
                        cycleInspectBuilding(1);
                    }
                } else if (key == sf::Keyboard::LBracket) {
                    cycleInspectBuilding(-1);
                } else if (key == sf::Keyboard::RBracket) {
                    cycleInspectBuilding(1);
                } else if (key == sf::Keyboard::Equal || key == sf::Keyboard::Add) {
                    camera_.adjustZoom(1.12f);
                } else if (key == sf::Keyboard::Hyphen || key == sf::Keyboard::Subtract) {
                    camera_.adjustZoom(1.f / 1.12f);
                } else if (key == sf::Keyboard::E) {
                    if (nearbyBuilding_) {
                        inspectedBuilding_ = nearbyBuilding_;
                        const auto& bs = map_.getBuildings();
                        for (std::size_t i = 0; i < bs.size(); ++i) {
                            if (&bs[i] == nearbyBuilding_) {
                                inspectorIndex_ = i;
                                break;
                            }
                        }
                    } else if (cameraMode_ == CameraMode::Inspector && !map_.getBuildings().empty()) {
                        inspectedBuilding_ = &map_.getBuildings()[inspectorIndex_];
                    }
                }
                break;
            case GameState::Paused:
                if (key == sf::Keyboard::P || key == sf::Keyboard::Escape) state_ = GameState::Playing;
                else if (key == sf::Keyboard::M) state_ = GameState::Menu;
                break;
            case GameState::Results:
                if (key == sf::Keyboard::Enter) startRound();
                else if (key == sf::Keyboard::M || key == sf::Keyboard::Escape) state_ = GameState::Menu;
                break;
        }
    }
}

void Game::handleClick(sf::Vector2f point) {
    switch (state_) {
        case GameState::Menu:
            if (showRules_) {
                if (kRulesClose.contains(point) || !kRulesPanel.contains(point)) showRules_ = false;
            } else if (kMenuStart.contains(point)) startRound();
            else if (kMenuHow.contains(point)) showRules_ = true;
            else if (kMenuQuit.contains(point)) window_.close();
            break;
        case GameState::Paused:
            if (kPauseResume.contains(point)) state_ = GameState::Playing;
            else if (kPauseMenu.contains(point)) state_ = GameState::Menu;
            break;
        case GameState::Results:
            if (kResultsAgain.contains(point)) startRound();
            else if (kResultsMenu.contains(point)) state_ = GameState::Menu;
            break;
        case GameState::Playing:
            if (inspectedBuilding_) {
                if (kInspectPrev.contains(point)) cycleInspectBuilding(-1);
                else if (kInspectNext.contains(point)) cycleInspectBuilding(1);
                else if (kInspectClose.contains(point) || !kInspectPanel.contains(point)) {
                    inspectedBuilding_ = nullptr;
                }
                break;
            }
            if (kCamBtn1.contains(point)) setCameraMode(CameraMode::Follow);
            else if (kCamBtn2.contains(point)) setCameraMode(CameraMode::BirdsEye);
            else if (kCamBtn3.contains(point)) setCameraMode(CameraMode::Inspector);
            break;
    }
}

void Game::update(float dt) {
    if (state_ == GameState::Playing) {
        updatePlaying(dt);
    }
}

void Game::updatePlaying(float dt) {
    if (messageTimer_ > 0.f) {
        messageTimer_ -= dt;
    }
    if (dialogueTimer_ > 0.f) {
        dialogueTimer_ -= dt;
    }

    if (inspectedBuilding_) {
        return;
    }

    if (cameraMode_ == CameraMode::Inspector) {
        // Free pan camera around campus buildings
        const sf::Vector2f panDir = readDirection();
        if (panDir.x != 0.f || panDir.y != 0.f) {
            camera_.pan(sf::Vector2f(panDir.x * 780.f * dt, panDir.y * 780.f * dt));
        }
    } else {
        timeRemaining_ -= dt;
        player_.move(readDirection(), dt, map_);
        if (cameraMode_ == CameraMode::Follow) {
            camera_.follow(player_.getPosition(), dt);
        }
    }

    for (NPC& npc : npcs_) {
        if (npc.tryStartConversation(player_.getPosition(), questManager_)) {
            activateQuestItem(npc.getQuestId());
            const QuestDefinition& quest = questManager_.getDefinition(npc.getQuestId());
            // The hint names the real area where this quest's item was placed this round.
            std::string hint;
            for (const auto& item : collectibles_) {
                if (item->isQuestItem() && item->getQuestId() == npc.getQuestId()) {
                    hint = " Hint: I think I lost it " + map_.describeLocation(item->getPosition()) + ".";
                    break;
                }
            }
            showDialogue(npc.getName(), quest.introduction + hint);
            showMessage("Quest started: " + quest.title);
        }
    }

    nearbyBuilding_ = map_.findNearbyBuilding(player_.getPosition());

    for (const auto& item : collectibles_) {
        item->update(dt);
        if (item->isAvailable() && !item->isCollected() &&
            player_.getBounds().intersects(item->getBounds())) {
            if (item->collect(*this) && item->isRequired()) {
                ++requiredFound_;
                if (item->isTimeBonus()) {
                    ++bonusFound_;
                }
                if (item->isQuestItem()) {
                    const int questId = item->getQuestId();
                    if (questManager_.completeQuest(questId)) {
                        ++questCompleted_;
                        for (NPC& npc : npcs_) {
                            if (npc.getQuestId() == questId) {
                                npc.markCompleted();
                                break;
                            }
                        }
                        const QuestDefinition& quest = questManager_.getDefinition(questId);
                        showDialogue(quest.npcName, quest.completionText);
                        showMessage("Quest completed! " + quest.title);
                    }
                }
            }
        }
    }

    if (requiredFound_ >= requiredTotal_ && questManager_.allCompleted()) {
        endRound("Scavenger hunt complete!");
    } else if (timeRemaining_ <= 0.f) {
        timeRemaining_ = 0.f;
        endRound("Time's up!");
    }
}

sf::Vector2f Game::readDirection() const {
    sf::Vector2f dir(0.f, 0.f);
    if (!window_.hasFocus()) {
        return dir;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Up))    dir.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  dir.y += 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left))  dir.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) dir.x += 1.f;
    return dir;
}

void Game::startRound() {
    collectibles_ = LevelData::makeDefaultCollectibles(map_);
    questManager_.reset();
    for (NPC& npc : npcs_) {
        npc.reset();
    }
    requiredTotal_ = 0;
    for (const auto& item : collectibles_) {
        if (item->isRequired()) ++requiredTotal_;
    }
    requiredFound_ = 0;
    bonusFound_ = 0;
    questCompleted_ = 0;
    timeRemaining_ = LevelData::ROUND_SECONDS;
    scoreManager_.resetScore();
    player_.reset(LevelData::PLAYER_START);
    cameraMode_ = CameraMode::Follow;
    camera_.setZoom(kExplorerZoom);
    camera_.centerOn(player_.getPosition());
    nearbyBuilding_ = nullptr;
    inspectedBuilding_ = nullptr;
    inspectorIndex_ = 0;
    message_.clear();
    messageTimer_ = 0.f;
    dialogueSpeaker_.clear();
    dialogueText_.clear();
    dialogueTimer_ = 0.f;
    state_ = GameState::Playing;
    showMessage("Explore COMSATS! Meet students to unlock their four quests.");
}

void Game::endRound(const std::string& reason) {
    endReason_ = reason;
    inspectedBuilding_ = nullptr;
    scoreManager_.saveBestIfNeeded();
    state_ = GameState::Results;
}

void Game::addScore(int points) {
    scoreManager_.addPoints(points);
}

void Game::addTime(float seconds) {
    timeRemaining_ = std::max(0.f, timeRemaining_ + seconds);
}

void Game::activateQuestItem(int questId) {
    for (const auto& item : collectibles_) {
        if (item->isQuestItem() && item->getQuestId() == questId) {
            item->setAvailable(true);
            return;
        }
    }
}

void Game::showDialogue(const std::string& speaker, const std::string& text) {
    dialogueSpeaker_ = speaker;
    dialogueText_ = text;
    dialogueTimer_ = 7.5f;
}

void Game::showMessage(const std::string& text) {
    message_ = text;
    messageTimer_ = 2.6f;
}

void Game::render() {
    window_.clear(sf::Color(8, 12, 22));
    window_.setView(uiView_);
    switch (state_) {
        case GameState::Menu:    renderMenu(); break;
        case GameState::Playing:
            renderWorld();
            renderHud();
            renderMinimap();
            renderQuestPanel();
            renderDialogue();
            if (inspectedBuilding_) {
                renderBuildingInspectorModal();
            }
            break;
        case GameState::Paused:  renderWorld(); renderHud(); renderMinimap(); renderPaused(); break;
        case GameState::Results: renderResults(); break;
    }
    window_.display();
}

bool Game::isHovered(const sf::FloatRect& rect) const {
    const sf::Vector2f mouse = window_.mapPixelToCoords(sf::Mouse::getPosition(window_), uiView_);
    return rect.contains(mouse);
}

void Game::drawTextureFit(const sf::Texture& texture, const sf::FloatRect& box, float opacity) {
    sf::Sprite sprite(texture);
    const sf::FloatRect local = sprite.getLocalBounds();
    if (local.width <= 0.f || local.height <= 0.f) {
        return;
    }
    const float scale = std::min(box.width / local.width, box.height / local.height);
    sprite.setScale(scale, scale);
    sprite.setOrigin(local.left + local.width / 2.f, local.top + local.height / 2.f);
    sprite.setPosition(box.left + box.width / 2.f, box.top + box.height / 2.f);
    sprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(std::max(0.f, std::min(255.f, opacity)))));
    window_.draw(sprite);
}

void Game::drawButton(const sf::FloatRect& rect, const std::string& label, bool primary) {
    const bool hovered = isHovered(rect);

    drawRoundedRect(window_, sf::FloatRect(rect.left, rect.top + 5.f, rect.width, rect.height), 14.f,
                    sf::Color(0, 0, 0, 90));

    sf::Color fill;
    sf::Color border;
    sf::Color textColor;
    if (primary) {
        fill = hovered ? sf::Color(255, 224, 120) : kGold;
        border = hovered ? sf::Color(255, 248, 205) : sf::Color(255, 230, 150, 190);
        textColor = sf::Color(17, 23, 36);
    } else {
        fill = hovered ? sf::Color(42, 60, 88, 248) : sf::Color(23, 34, 52, 238);
        border = hovered ? sf::Color(186, 210, 242, 220) : sf::Color(108, 133, 172, 150);
        textColor = kText;
    }

    drawRoundedRect(window_, rect, 14.f, fill, border, 2.f);
    drawTextInRect(window_, font_, label, 18, rect, textColor);
}

void Game::renderBackdrop(float dim) {
    window_.setView(uiView_);

    const sf::FloatRect world = map_.getBounds();
    const float scale = std::max(WINDOW_WIDTH / world.width, WINDOW_HEIGHT / world.height);

    sf::View backdrop;
    backdrop.setViewport(uiView_.getViewport());
    backdrop.setSize(static_cast<float>(WINDOW_WIDTH) / scale,
                     static_cast<float>(WINDOW_HEIGHT) / scale);
    backdrop.setCenter(world.left + world.width / 2.f, world.top + world.height / 2.f);
    window_.setView(backdrop);

    map_.drawGround(window_, &assets_);

    std::vector<const MapProp*> props;
    props.reserve(map_.getProps().size());
    for (const MapProp& prop : map_.getProps()) {
        if (!prop.groundLayer) {
            props.push_back(&prop);
        }
    }
    std::stable_sort(props.begin(), props.end(),
                     [](const MapProp* a, const MapProp* b) { return a->sortY < b->sortY; });
    for (const MapProp* prop : props) {
        CampusMap::drawProp(window_, *prop, &assets_);
    }

    window_.setView(uiView_);

    const auto baseAlpha = static_cast<sf::Uint8>(std::max(0.f, std::min(255.f, dim * 255.f)));
    drawVerticalGradient(window_, sf::FloatRect(0.f, 0.f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)),
                         sf::Color(7, 11, 22, baseAlpha), sf::Color(10, 17, 32, static_cast<sf::Uint8>(std::min(255, baseAlpha + 18))));
    drawHorizontalGradient(window_, sf::FloatRect(0.f, 0.f, 920.f, static_cast<float>(WINDOW_HEIGHT)),
                           sf::Color(6, 10, 20, 228), sf::Color(6, 10, 20, 0));
    drawVerticalGradient(window_, sf::FloatRect(0.f, 0.f, static_cast<float>(WINDOW_WIDTH), 150.f),
                         sf::Color(4, 8, 16, 170), sf::Color(4, 8, 16, 0));
    drawVerticalGradient(window_, sf::FloatRect(0.f, static_cast<float>(WINDOW_HEIGHT) - 150.f,
                                                static_cast<float>(WINDOW_WIDTH), 150.f),
                         sf::Color(4, 8, 16, 0), sf::Color(4, 8, 16, 170));
}

void Game::renderMenu() {
    window_.setView(uiView_);

    // Illustrated campus map as the background, scaled uniformly ("cover") so it is never stretched.
    if (const sf::Texture* map = assets_.getTexture("menu_map")) {
        sf::Sprite bg(*map);
        const sf::Vector2u sz = map->getSize();
        const float scale = std::max(static_cast<float>(WINDOW_WIDTH) / sz.x, static_cast<float>(WINDOW_HEIGHT) / sz.y);
        bg.setScale(scale, scale);
        bg.setOrigin(sz.x / 2.f, sz.y / 2.f);
        bg.setPosition(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f);
        window_.draw(bg);
        drawVerticalGradient(window_, sf::FloatRect(0.f, 0.f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)),
                             sf::Color(6, 12, 24, 120), sf::Color(6, 12, 24, 170));
    } else {
        renderBackdrop(0.45f);
    }

    // Title block 
    const float cx = WINDOW_WIDTH / 2.f;
    drawTextAt(window_, font_, "CAMPUS QUEST", 84, cx + 3.f, 83.f, sf::Color(0, 0, 0, 150), Align::Center);
    drawTextAt(window_, font_, "CAMPUS QUEST", 84, cx, 80.f, kGold, Align::Center, 3.f);
    sf::RectangleShape accent(sf::Vector2f(180.f, 5.f));
    accent.setOrigin(90.f, 0.f);
    accent.setPosition(cx, 202.f);
    accent.setFillColor(kGold);
    window_.draw(accent);
    drawTextAt(window_, font_, "COMSATS UNIVERSITY ISLAMABAD", 26, cx, 228.f, kText, Align::Center, 2.f);

    drawButton(kMenuStart, "START GAME", true);
    drawButton(kMenuHow, "HOW TO PLAY", false);
    drawButton(kMenuQuit, "EXIT", false);

    drawTextAt(window_, font_, "ENTER  start   ·   H  how to play   ·   ESC  exit",
               13, cx, 596.f, kMuted, Align::Center, 1.f);
    drawTextAt(window_, font_, "BEST SCORE  " + std::to_string(scoreManager_.getBestScore()),
               14, cx, 626.f, kGoldSoft, Align::Center, 1.f);

    if (showRules_) {
        sf::RectangleShape veil(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
        veil.setFillColor(sf::Color(0, 0, 0, 215));
        window_.draw(veil);
        drawShadow(window_, kRulesPanel, 24.f, 10.f, 130);
        drawRoundedRect(window_, kRulesPanel, 24.f, sf::Color(14, 22, 38, 255), sf::Color(240, 191, 72, 140), 2.f);
        drawTextAt(window_, font_, "HOW TO PLAY", 34, cx, kRulesPanel.top + 26.f, kGold, Align::Center);
        const char* rules[] = {
            "1.  Explore the COMSATS campus using WASD or arrow keys.",
            "2.  Meet the four NPCs to receive hints and unlock their quests.",
            "3.  Find and collect the four quest items after unlocking them.",
            "4.  Find four additional bonus items to gain extra time.",
            "5.  Each bonus item adds 15 seconds.",
            "6.  Complete all eight objectives before time runs out."};
        float y = kRulesPanel.top + 90.f;
        for (const char* line : rules) {
            drawTextAt(window_, font_, line, 19, kRulesPanel.left + 50.f, y, kText);
            y += 40.f;
        }
        drawTextAt(window_, font_, "Starting time: 1 minute", 18, kRulesPanel.left + 50.f, y + 14.f, kGoldSoft);
        drawTextAt(window_, font_, "Bonus reward: +15 seconds per bonus item", 18, kRulesPanel.left + 50.f, y + 46.f, kGoldSoft);
        drawTextAt(window_, font_, "Total objectives: 8", 18, kRulesPanel.left + 50.f, y + 78.f, kGoldSoft);
        drawButton(kRulesClose, "BACK", true);
    }
}

void Game::renderWorld() {
    window_.setView(camera_.getView());

    map_.drawGround(window_, &assets_);

    const auto& props = map_.getProps();
    std::vector<RenderItem> drawList;
    drawList.reserve(props.size() + collectibles_.size() + npcs_.size() + 1);

    // Only depth-sort what is near the camera (the map now has hundreds of trees).
    const sf::View& view = camera_.getView();
    const sf::FloatRect visible(view.getCenter().x - view.getSize().x / 2.f - 320.f,
                                view.getCenter().y - view.getSize().y / 2.f - 120.f,
                                view.getSize().x + 640.f, view.getSize().y + 520.f);
    for (std::size_t i = 0; i < props.size(); ++i) {
        if (!props[i].groundLayer && visible.contains(props[i].anchorPos)) {
            drawList.push_back({props[i].sortY, RenderItem::Kind::Prop, i});
        }
    }
    for (std::size_t i = 0; i < collectibles_.size(); ++i) {
        if (collectibles_[i]->isAvailable() && !collectibles_[i]->isCollected()) {
            drawList.push_back({collectibles_[i]->getPosition().y, RenderItem::Kind::Collectible, i});
        }
    }
    for (std::size_t i = 0; i < npcs_.size(); ++i) {
        drawList.push_back({npcs_[i].getPosition().y, RenderItem::Kind::NPC, i});
    }
    drawList.push_back({player_.getPosition().y, RenderItem::Kind::Player, 0});

    std::stable_sort(drawList.begin(), drawList.end(),
                     [](const RenderItem& a, const RenderItem& b) { return a.sortY < b.sortY; });

    for (const RenderItem& entry : drawList) {
        switch (entry.kind) {
            case RenderItem::Kind::Prop:
                CampusMap::drawProp(window_, props[entry.index], &assets_);
                break;
            case RenderItem::Kind::Collectible:
                collectibles_[entry.index]->draw(window_, &assets_);
                break;
            case RenderItem::Kind::NPC:
                npcs_[entry.index].draw(window_, &assets_, questManager_);
                break;
            case RenderItem::Kind::Player:
                player_.draw(window_, &assets_);
                break;
        }
    }

    const BuildingInfo* activeHighlight = nearbyBuilding_;
    if (cameraMode_ == CameraMode::Inspector && !map_.getBuildings().empty()) {
        activeHighlight = &map_.getBuildings()[inspectorIndex_];
    }
    map_.drawLandmarkLabels(window_, font_, activeHighlight);
    window_.setView(uiView_);
}

void Game::renderHud() {
    const float w = static_cast<float>(WINDOW_WIDTH);

    drawVerticalGradient(window_, sf::FloatRect(0.f, 0.f, w, HUD_HEIGHT),
                         sf::Color(11, 17, 30, 250), sf::Color(19, 29, 48, 250));

    sf::RectangleShape goldLine(sf::Vector2f(w, 2.f));
    goldLine.setPosition(0.f, HUD_HEIGHT - 2.f);
    goldLine.setFillColor(sf::Color(240, 191, 72, 120));
    window_.draw(goldLine);

    sf::RectangleShape divider(sf::Vector2f(1.f, 40.f));
    divider.setFillColor(sf::Color(255, 255, 255, 28));
    divider.setPosition(168.f, 12.f);
    window_.draw(divider);
    divider.setPosition(516.f, 12.f);
    window_.draw(divider);
    divider.setPosition(830.f, 12.f);
    window_.draw(divider);

    // Score (left)
    drawTextAt(window_, font_, "SCORE", 11, 24.f, 9.f, kGoldSoft);
    drawTextAt(window_, font_, std::to_string(scoreManager_.getScore()), 24, 24.f, 24.f, kText);

    // Camera Mode Switcher (left-center)
    struct CamBtn { sf::FloatRect rect; CameraMode mode; const char* label; };
    const CamBtn camBtns[] = {
        {kCamBtn1, CameraMode::Follow,    "1 Follow"},
        {kCamBtn2, CameraMode::BirdsEye,  "2 Bird's-Eye"},
        {kCamBtn3, CameraMode::Inspector, "3 Inspector"},
    };
    for (const auto& cb : camBtns) {
        const bool active = (cameraMode_ == cb.mode);
        const bool hov = isHovered(cb.rect);
        const sf::Color bg = active ? kGold : (hov ? sf::Color(44, 62, 92) : sf::Color(24, 36, 56));
        const sf::Color bd = active ? sf::Color(255, 242, 185) : sf::Color(110, 136, 172, 135);
        const sf::Color fg = active ? sf::Color(16, 22, 34) : kText;
        drawRoundedRect(window_, cb.rect, 9.f, bg, bd, 1.f);
        drawTextInRect(window_, font_, cb.label, 12, cb.rect, fg);
    }

    // Timer (center-right)
    const float timeFraction = std::max(0.f, std::min(1.f, timeRemaining_ / LevelData::ROUND_SECONDS));
    const sf::Color timerColor = timeFraction <= 0.15f ? kRed
                                 : (timeFraction <= 0.35f ? kGoldSoft : sf::Color(235, 243, 255));
    drawTextAt(window_, font_, "TIME LEFT", 11, 673.f, 9.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, formatClock(timeRemaining_), 23, 673.f, 23.f, timerColor, Align::Center);

    const sf::FloatRect barBg(548.f, 54.f, 250.f, 5.f);
    drawRoundedRect(window_, barBg, 2.5f, sf::Color(255, 255, 255, 26));
    if (timeFraction > 0.f) {
        drawRoundedRect(window_, sf::FloatRect(barBg.left, barBg.top, barBg.width * timeFraction, barBg.height),
                        2.5f, timerColor);
    }

    // Objective progress (right): four bonuses, four quests, eight total.
    drawTextAt(window_, font_, "BONUS", 10, 910.f, 9.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, std::to_string(bonusFound_) + " / 4", 20,
               910.f, 24.f, kText, Align::Center);
    drawTextAt(window_, font_, "QUESTS", 10, 1045.f, 9.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, std::to_string(questCompleted_) + " / 4", 20,
               1045.f, 24.f, kText, Align::Center);
    drawTextAt(window_, font_, "OBJECTIVES", 10, w - 24.f, 9.f, kGoldSoft, Align::Right);
    drawTextAt(window_, font_, std::to_string(requiredFound_) + " / 8",
               20, w - 24.f, 24.f, kText, Align::Right);

    // Floating notification pill
    if (messageTimer_ > 0.f && !message_.empty()) {
        sf::Text measure(U(message_), font_, 15);
        const sf::FloatRect bounds = measure.getLocalBounds();
        const float pillWidth = bounds.width + 42.f;
        const float alpha = std::max(0.f, std::min(1.f, messageTimer_ / 0.5f));
        const sf::FloatRect pill(w / 2.f - pillWidth / 2.f, HUD_HEIGHT + 12.f, pillWidth, 34.f);
        drawRoundedRect(window_, pill, 17.f,
                        sf::Color(12, 19, 33, static_cast<sf::Uint8>(228.f * alpha)),
                        sf::Color(240, 191, 72, static_cast<sf::Uint8>(165.f * alpha)), 1.f);
        drawTextInRect(window_, font_, message_, 15, pill,
                       sf::Color(255, 240, 175, static_cast<sf::Uint8>(255.f * alpha)));
    }

    // Bottom-left compact Controls / Mode status bar
    const sf::FloatRect ctrlBar(20.f, static_cast<float>(WINDOW_HEIGHT) - 52.f, 470.f, 34.f);
    drawRoundedRect(window_, ctrlBar, 12.f, sf::Color(11, 18, 31, 224),
                    sf::Color(240, 191, 72, 75), 1.f);
    const std::string ctrlText = (cameraMode_ == CameraMode::Inspector)
        ? "WASD Pan   ·   Tab / [ ] Cycle Building   ·   E Detail Card   ·   1 Follow"
        : "WASD Move   ·   1/2/3 Cameras   ·   Scroll Zoom   ·   E Inspect   ·   P Pause";
    drawTextInRect(window_, font_, ctrlText, 12, ctrlBar, kMuted);

    // Building Proximity / Inspector Action Banner
    const BuildingInfo* promptBld = nearbyBuilding_;
    if (!promptBld && cameraMode_ == CameraMode::Inspector && !map_.getBuildings().empty()) {
        promptBld = &map_.getBuildings()[inspectorIndex_];
    }
    if (promptBld && !inspectedBuilding_) {
        const std::string prompt = "[E] Inspect " + promptBld->name + "  —  " + promptBld->orientationNote;
        sf::Text measure(U(prompt), font_, 14);
        const float bw = std::min(680.f, measure.getLocalBounds().width + 40.f);
        const sf::FloatRect pbox(w / 2.f - bw / 2.f, static_cast<float>(WINDOW_HEIGHT) - 96.f, bw, 36.f);
        drawRoundedRect(window_, pbox, 18.f, sf::Color(14, 22, 38, 236),
                        sf::Color(240, 191, 72, 200), 1.5f);
        drawTextInRect(window_, font_, prompt, 14, pbox, kGoldSoft);
    }
}

void Game::renderQuestPanel() {
    const sf::FloatRect panel(20.f, 82.f, 350.f, 202.f);
    drawShadow(window_, panel, 16.f, 6.f, 90);
    drawRoundedRect(window_, panel, 14.f, sf::Color(11, 18, 31, 232),
                    sf::Color(240, 191, 72, 95), 1.f);

    drawTextAt(window_, font_, "QUEST OBJECTIVES", 12, panel.left + 16.f,
               panel.top + 12.f, kGoldSoft);
    drawTextAt(window_, font_,
               std::to_string(questCompleted_) + " / 4 complete",
               11, panel.left + panel.width - 16.f, panel.top + 13.f,
               kMuted, Align::Right);

    for (std::size_t i = 0; i < questManager_.getQuestCount(); ++i) {
        const QuestDefinition& quest = questManager_.getDefinition(static_cast<int>(i));
        const QuestState state = questManager_.getState(static_cast<int>(i));
        const float y = panel.top + 39.f + static_cast<float>(i) * 38.f;

        sf::Color stateColor = kDim;
        std::string marker = "[ ]";
        if (state == QuestState::Active) {
            stateColor = kCyan;
            marker = "[>]";
        } else if (state == QuestState::Completed) {
            stateColor = kGreen;
            marker = "[✓]";
        }
        drawTextAt(window_, font_, marker, 12, panel.left + 14.f, y, stateColor);
        drawTextAt(window_, font_, wrapText(font_, quest.objective, 11, panel.width - 58.f),
                   11, panel.left + 46.f, y, state == QuestState::NotStarted ? kMuted : stateColor);
    }
}

void Game::renderDialogue() {
    if (dialogueTimer_ <= 0.f || dialogueText_.empty()) {
        return;
    }

    const sf::FloatRect panel(350.f, 558.f, 600.f, 96.f);
    drawShadow(window_, panel, 18.f, 7.f, 120);
    drawRoundedRect(window_, panel, 16.f, sf::Color(10, 18, 31, 245),
                    sf::Color(88, 214, 246, 180), 1.5f);
    drawTextAt(window_, font_, dialogueSpeaker_, 13, panel.left + 18.f,
               panel.top + 12.f, kGoldSoft);
    drawTextAt(window_, font_, wrapText(font_, dialogueText_, 13, panel.width - 36.f),
               13, panel.left + 18.f, panel.top + 35.f, kText);
}

void Game::renderMinimap() {
    const sf::FloatRect world = map_.getBounds();
    const float cardW = 266.f;
    const float pad = 12.f;
    const float headerH = 26.f;
    const float mapW = cardW - pad * 2.f;
    const float mapH = mapW * (world.height / world.width);
    const float cardH = headerH + mapH + pad;
    const float cardX = static_cast<float>(WINDOW_WIDTH) - cardW - 20.f;
    const float cardY = static_cast<float>(WINDOW_HEIGHT) - cardH - 20.f;

    const sf::FloatRect card(cardX, cardY, cardW, cardH);
    drawShadow(window_, card, 16.f, 6.f, 105);
    drawRoundedRect(window_, card, 16.f, sf::Color(11, 18, 31, 236),
                    sf::Color(240, 191, 72, 85), 1.5f);

    drawTextAt(window_, font_, "COMSATS CAMPUS MAP", 11, cardX + pad, cardY + 8.f, kGoldSoft);
    drawTextAt(window_, font_, "N ^", 11, cardX + cardW - pad, cardY + 8.f, kMuted, Align::Right);

    const sf::FloatRect mapBox(cardX + pad, cardY + headerH, mapW, mapH);
    drawRoundedRect(window_, mapBox, 8.f, sf::Color(20, 42, 28, 245),
                    sf::Color(255, 255, 255, 30), 1.f);

    const float sx = mapBox.width / world.width;
    const float sy = mapBox.height / world.height;

    // Roads on minimap
    for (const RoadRect& rd : map_.getRoads()) {
        sf::RectangleShape r(sf::Vector2f(std::max(1.5f, rd.area.width * sx),
                                          std::max(1.5f, rd.area.height * sy)));
        r.setPosition(mapBox.left + rd.area.left * sx, mapBox.top + rd.area.top * sy);
        r.setFillColor(rd.pedestrianOnly
                           ? sf::Color(181, 186, 185, 205)
                           : sf::Color(67, 73, 79, 235));
        r.setOutlineColor(rd.pedestrianOnly
                              ? sf::Color(111, 118, 119, 210)
                              : sf::Color(31, 36, 41, 235));
        r.setOutlineThickness(0.5f);
        window_.draw(r);
    }

    // Core landmarks
    for (const Landmark& lm : map_.getLandmarks()) {
        sf::RectangleShape r(sf::Vector2f(lm.area.width * sx, lm.area.height * sy));
        r.setPosition(mapBox.left + lm.area.left * sx, mapBox.top + lm.area.top * sy);
        r.setFillColor(lm.blocksMovement ? sf::Color(196, 146, 106, 225) : sf::Color(76, 160, 88, 180));
        window_.draw(r);
    }

    // Additional buildings
    for (const BuildingInfo& b : map_.getBuildings()) {
        sf::RectangleShape r(sf::Vector2f(b.footprint.width * sx, b.footprint.height * sy));
        r.setPosition(mapBox.left + b.footprint.left * sx, mapBox.top + b.footprint.top * sy);
        r.setFillColor(sf::Color(210, 152, 108, 230));
        window_.draw(r);
    }

    // Active camera view box
    const sf::Vector2f camCenter = camera_.getCenter();
    const sf::Vector2f camSize = camera_.getViewSize();
    const float vx = std::max(0.f, (camCenter.x - camSize.x / 2.f)) * sx;
    const float vy = std::max(0.f, (camCenter.y - camSize.y / 2.f)) * sy;
    const float vw = std::min(mapW - vx, camSize.x * sx);
    const float vh = std::min(mapH - vy, camSize.y * sy);
    sf::RectangleShape camRect(sf::Vector2f(std::max(4.f, vw), std::max(4.f, vh)));
    camRect.setPosition(mapBox.left + vx, mapBox.top + vy);
    camRect.setFillColor(sf::Color::Transparent);
    camRect.setOutlineColor(sf::Color(255, 255, 255, 110));
    camRect.setOutlineThickness(1.f);
    window_.draw(camRect);

    // Collectibles
    for (const auto& item : collectibles_) {
        if (item->isCollected()) continue;
        if (!item->isAvailable()) continue;
        sf::CircleShape dot(2.8f);
        dot.setOrigin(2.8f, 2.8f);
        dot.setPosition(mapBox.left + item->getPosition().x * sx,
                        mapBox.top + item->getPosition().y * sy);
        dot.setFillColor(item->isTimeBonus() ? kCyan : kGold);
        window_.draw(dot);
    }

    // Player dot
    sf::CircleShape playerDot(4.5f);
    playerDot.setOrigin(4.5f, 4.5f);
    playerDot.setPosition(mapBox.left + player_.getPosition().x * sx,
                          mapBox.top + player_.getPosition().y * sy);
    playerDot.setFillColor(sf::Color(255, 82, 82));
    playerDot.setOutlineColor(sf::Color::White);
    playerDot.setOutlineThickness(1.5f);
    window_.draw(playerDot);
}

void Game::renderBuildingInspectorModal() {
    if (!inspectedBuilding_) return;

    sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    overlay.setFillColor(sf::Color(4, 8, 16, 175));
    window_.draw(overlay);

    drawShadow(window_, kInspectPanel, 24.f, 12.f, 150);
    drawRoundedRect(window_, kInspectPanel, 24.f, sf::Color(15, 23, 39, 250),
                    sf::Color(240, 191, 72, 125), 1.5f);

    const float px = kInspectPanel.left;
    const float py = kInspectPanel.top;

    drawTextAt(window_, font_, "COMSATS ARCHITECTURAL DIRECTORY", 12, px + 36.f, py + 24.f, kGoldSoft);
    drawTextAt(window_, font_, inspectedBuilding_->name, 34, px + 36.f, py + 44.f, kText);
    drawTextAt(window_, font_, inspectedBuilding_->subtitle, 16, px + 36.f, py + 88.f, kMuted);

    // Crisp aspect-ratio-preserved elevation preview box
    const sf::FloatRect previewBox(px + 36.f, py + 124.f, 460.f, 338.f);
    drawRoundedRect(window_, previewBox, 16.f, sf::Color(25, 42, 62),
                    sf::Color(240, 191, 72, 85), 1.f);
    drawVerticalGradient(window_, sf::FloatRect(previewBox.left + 2.f, previewBox.top + 2.f,
                                                previewBox.width - 4.f, previewBox.height - 4.f),
                         sf::Color(68, 118, 168), sf::Color(32, 54, 72));
    if (const sf::Texture* tex = assets_.getTexture(inspectedBuilding_->textureKey)) {
        drawTextureFit(*tex, sf::FloatRect(previewBox.left + 16.f, previewBox.top + 16.f,
                                           previewBox.width - 32.f, previewBox.height - 32.f));
    }

    // Right column architectural details
    const float rx = px + 522.f;
    const float rw = kInspectPanel.width - 558.f;

    const sf::FloatRect orientBox(rx, py + 124.f, rw, 92.f);
    drawRoundedRect(window_, orientBox, 14.f, sf::Color(255, 255, 255, 10),
                    sf::Color(240, 191, 72, 65), 1.f);
    drawTextAt(window_, font_, "ORIENTATION & ROAD ALIGNMENT", 11, rx + 16.f, orientBox.top + 14.f, kGoldSoft);
    drawTextAt(window_, font_, wrapText(font_, inspectedBuilding_->orientationNote, 15, rw - 32.f),
               15, rx + 16.f, orientBox.top + 36.f, kText);

    const sf::FloatRect descBox(rx, py + 230.f, rw, 156.f);
    drawRoundedRect(window_, descBox, 14.f, sf::Color(255, 255, 255, 10),
                    sf::Color(255, 255, 255, 28), 1.f);
    drawTextAt(window_, font_, "ARCHITECTURAL FEATURES", 11, rx + 16.f, descBox.top + 14.f, kGoldSoft);
    drawTextAt(window_, font_, wrapText(font_, inspectedBuilding_->details, 15, rw - 32.f),
               15, rx + 16.f, descBox.top + 36.f, kMuted);

    const sf::FloatRect footBox(rx, py + 400.f, rw, 62.f);
    drawRoundedRect(window_, footBox, 14.f, sf::Color(255, 255, 255, 8),
                    sf::Color(255, 255, 255, 24), 1.f);
    char dims[96];
    std::snprintf(dims, sizeof(dims), "Footprint: %.0f x %.0f px   |   World Pos: (%.0f, %.0f)",
                  inspectedBuilding_->footprint.width, inspectedBuilding_->footprint.height,
                  inspectedBuilding_->focusPoint.x, inspectedBuilding_->focusPoint.y);
    drawTextAt(window_, font_, "DIMENSIONS & PLACEMENT", 11, rx + 16.f, footBox.top + 10.f, kGoldSoft);
    drawTextAt(window_, font_, dims, 14, rx + 16.f, footBox.top + 31.f, kText);

    drawButton(kInspectPrev, "< PREV", false);
    drawButton(kInspectNext, "NEXT >", false);
    drawButton(kInspectClose, "CLOSE [E]", true);
}

void Game::renderPaused() {
    sf::RectangleShape overlay(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    overlay.setFillColor(sf::Color(4, 8, 16, 168));
    window_.draw(overlay);

    drawShadow(window_, kPausePanel, 24.f, 12.f, 130);
    drawRoundedRect(window_, kPausePanel, 24.f, sf::Color(16, 24, 40, 250),
                    sf::Color(240, 191, 72, 100), 1.5f);

    const float centreX = static_cast<float>(WINDOW_WIDTH) / 2.f;
    drawTextAt(window_, font_, "PAUSED", 44, centreX, 202.f, kText, Align::Center);

    sf::RectangleShape accent(sf::Vector2f(72.f, 4.f));
    accent.setPosition(centreX - 36.f, 264.f);
    accent.setFillColor(kGold);
    window_.draw(accent);

    drawTextAt(window_, font_, "Take a breath - the campus will wait.", 16, centreX, 282.f,
               kMuted, Align::Center);

    const sf::FloatRect scoreCard(400.f, 318.f, 220.f, 58.f);
    const sf::FloatRect timeCard(660.f, 318.f, 220.f, 58.f);
    for (const sf::FloatRect* card : {&scoreCard, &timeCard}) {
        drawRoundedRect(window_, *card, 12.f, sf::Color(255, 255, 255, 10),
                        sf::Color(255, 255, 255, 30), 1.f);
    }
    drawTextAt(window_, font_, "SCORE", 10, scoreCard.left + scoreCard.width / 2.f,
               scoreCard.top + 10.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, std::to_string(scoreManager_.getScore()), 22,
               scoreCard.left + scoreCard.width / 2.f, scoreCard.top + 25.f, kText, Align::Center);
    drawTextAt(window_, font_, "TIME LEFT", 10, timeCard.left + timeCard.width / 2.f,
               timeCard.top + 10.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, formatClock(timeRemaining_), 22,
               timeCard.left + timeCard.width / 2.f, timeCard.top + 25.f, kText, Align::Center);

    drawButton(kPauseResume, "RESUME", true);
    drawButton(kPauseMenu, "MAIN MENU", false);

    drawTextAt(window_, font_, "P / ESC  resume      M  main menu", 13, centreX, 482.f,
               kDim, Align::Center);
}

void Game::renderResults() {
    renderBackdrop(0.62f);

    drawShadow(window_, kResultsPanel, 26.f, 12.f, 140);
    drawRoundedRect(window_, kResultsPanel, 26.f, sf::Color(15, 23, 39, 248),
                    sf::Color(240, 191, 72, 100), 1.5f);

    const float centreX = static_cast<float>(WINDOW_WIDTH) / 2.f;

    sf::RectangleShape accent(sf::Vector2f(84.f, 5.f));
    accent.setPosition(centreX - 42.f, 104.f);
    accent.setFillColor(kGold);
    window_.draw(accent);

    drawTextAt(window_, font_, "ROUND COMPLETE", 12, centreX, 122.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, endReason_, 42, centreX, 148.f, kText, Align::Center);

    drawTextAt(window_, font_, "FINAL SCORE", 11, centreX, 222.f, kGoldSoft, Align::Center);
    drawTextAt(window_, font_, std::to_string(scoreManager_.getScore()), 64, centreX, 240.f,
               kGold, Align::Center);

    const sf::FloatRect stats(370.f, 326.f, 540.f, 132.f);
    drawRoundedRect(window_, stats, 16.f, sf::Color(255, 255, 255, 8),
                    sf::Color(255, 255, 255, 24), 1.f);

    struct StatRow { const char* label; std::string value; };
    const StatRow rows[] = {
        {"Items found", std::to_string(requiredFound_) + " / " + std::to_string(requiredTotal_)},
        {"Best score", std::to_string(scoreManager_.getBestScore())},
        {"Time remaining", formatClock(timeRemaining_)},
    };
    for (int i = 0; i < 3; ++i) {
        const float y = stats.top + 18.f + static_cast<float>(i) * 34.f;
        drawTextAt(window_, font_, rows[i].label, 16, stats.left + 24.f, y, kMuted);
        drawTextAt(window_, font_, rows[i].value, 16, stats.left + stats.width - 24.f, y, kText,
                   Align::Right);
    }

    if (scoreManager_.isNewBest()) {
        const sf::FloatRect badge(centreX - 104.f, 472.f, 208.f, 34.f);
        drawRoundedRect(window_, badge, 17.f, sf::Color(240, 191, 72, 30),
                        sf::Color(240, 191, 72, 150), 1.f);
        drawTextInRect(window_, font_, "NEW BEST SCORE!", 14, badge, kGoldSoft);
    }

    drawButton(kResultsAgain, "PLAY AGAIN", true);
    drawButton(kResultsMenu, "MAIN MENU", false);

    drawTextAt(window_, font_, "ENTER  play again      M / ESC  main menu", 13, centreX, 598.f,
               kDim, Align::Center);
}

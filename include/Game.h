// Game.h
// Owns the window, runs the main loop and holds all game objects (composition).
// Implements IGameContext so collectibles can add score/time without knowing about Game.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "IGameContext.h"
#include "AssetManager.h"
#include "Camera.h"
#include "Collectible.h"
#include "NPC.h"
#include "Player.h"
#include "CampusMap.h"
#include "ScoreManager.h"
#include "QuestManager.h"

enum class GameState { Menu, Playing, Paused, Results };
enum class CameraMode { Follow, BirdsEye, Inspector };

class Game : public IGameContext {
public:
    static constexpr unsigned WINDOW_WIDTH = 1280;
    static constexpr unsigned WINDOW_HEIGHT = 720;
    static constexpr float HUD_HEIGHT = 64.f;

    Game();                 // throws std::runtime_error if the font cannot be loaded
    void run();             // main loop: events -> update -> render

    // IGameContext
    void addScore(int points) override;
    void addTime(float seconds) override;
    void showMessage(const std::string& text) override;

    GameState getState() const { return state_; }
    float getTimeRemaining() const { return timeRemaining_; }

private:
    void processEvents();
    void update(float dt);
    void render();

    void startRound();
    void endRound(const std::string& reason);
    void updatePlaying(float dt);
    sf::Vector2f readDirection() const;
    void handleClick(sf::Vector2f point);
    void setCameraMode(CameraMode mode);
    void cycleInspectBuilding(int delta);
    void activateQuestItem(int questId);
    void showDialogue(const std::string& speaker, const std::string& text);

    void renderMenu();
    void renderBackdrop(float dim);
    void renderWorld();
    void renderHud();
    void renderMinimap();
    void renderBuildingInspectorModal();
    void renderQuestPanel();
    void renderDialogue();
    void renderPaused();
    void renderResults();

    void drawButton(const sf::FloatRect& rect, const std::string& label, bool primary);
    void drawTextureFit(const sf::Texture& texture, const sf::FloatRect& box, float opacity = 255.f);
    bool showRules_ = false;
    bool isHovered(const sf::FloatRect& rect) const;

    // --- members (composition: Game owns these) ---
    sf::RenderWindow window_;
    sf::View uiView_;
    sf::Font font_;
    GameState state_;
    CameraMode cameraMode_;

    AssetManager assets_;
    CampusMap map_;
    Camera camera_;
    Player player_;
    ScoreManager scoreManager_;
    std::vector<std::unique_ptr<Collectible>> collectibles_;
    QuestManager questManager_;
    std::vector<NPC> npcs_;

    float timeRemaining_;
    int requiredFound_;
    int requiredTotal_;
    int bonusFound_;
    int questCompleted_;
    std::string message_;
    float messageTimer_;
    std::string dialogueSpeaker_;
    std::string dialogueText_;
    float dialogueTimer_;
    std::string endReason_;

    const BuildingInfo* nearbyBuilding_;
    const BuildingInfo* inspectedBuilding_;
    std::size_t inspectorIndex_;
};

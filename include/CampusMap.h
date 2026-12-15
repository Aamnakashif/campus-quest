// CampusMap.h
// Stores the walkable area, obstacle rectangles, named landmarks, interactive buildings, and visual props of the campus.
// Supports both texture-backed 2.5D rendering (with AssetManager) and window-free logic tests.
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class AssetManager;

using RectList = std::vector<sf::FloatRect>;

struct Landmark {
    std::string name;
    sf::FloatRect area;
    sf::Color color;
    bool blocksMovement;   // buildings block the player, gates and lawns do not
};

struct BuildingInfo {
    std::string name;
    std::string subtitle;
    std::string textureKey;
    std::string orientationNote;
    std::string details;
    sf::FloatRect footprint;
    sf::FloatRect entranceZone;
    sf::Vector2f focusPoint;
};

struct MapProp {
    std::string textureKey;
    sf::IntRect textureRect;     // width == 0 means use full texture
    sf::Vector2f anchorPos;      // bottom-centre position in world space
    sf::Vector2f displaySize;    // target width, height in world pixels
    float sortY = 0.f;           // Y coordinate for painter's-algorithm depth sorting
    bool groundLayer = false;    // true for lawns/roundabout decals drawn under all characters
    bool castShadow = false;     // true for buildings/structures that cast a ground footprint shadow
};

struct RoadRect {
    sf::FloatRect area;
    sf::Color fill;
    sf::Color border;
    bool curbed = true;          // adds raised curb and sidewalk edge treatment
    bool pedestrianOnly = false; // renders as a sidewalk/path instead of vehicle asphalt
    bool marked = false;         // adds white edge lines, center dashes, and directional arrows
};

// A naturally shaped (irregular, rounded) patch of grass. The outline is star-shaped around `centre`.
struct Lawn {
    sf::Vector2f centre;
    std::vector<sf::Vector2f> outline;
    sf::Color fill;
};

class CampusMap {
public:
    explicit CampusMap(const sf::FloatRect& bounds);

    // Builds the COMSATS Islamabad campus layout used in the game.
    static CampusMap createDefaultCampus();

    void addObstacle(const sf::FloatRect& rect);
    void addLandmark(const Landmark& landmark);      // blocking landmarks also become obstacles
    void addBuilding(const BuildingInfo& building);  // interactive architectural entry metadata
    void addProp(const MapProp& prop);
    void addRoad(const RoadRect& road);
    void addLawn(const Lawn& lawn);

    // Builds an irregular, smooth lawn blob (ellipse with low-frequency wobble). Deterministic per seed.
    static Lawn makeLawn(sf::Vector2f centre, float radiusX, float radiusY, unsigned seed, sf::Color fill);

    // Plain-English place name for hints, e.g. "near the Physics Block".
    std::string describeLocation(sf::Vector2f point) const;

    // True when the whole rectangle is inside the map and touches no obstacle.
    bool isWalkable(const sf::FloatRect& area) const;

    // Returns pointer to building whose entrance zone contains point, or nullptr.
    const BuildingInfo* findNearbyBuilding(sf::Vector2f point) const;

    const sf::FloatRect& getBounds() const { return bounds_; }
    const RectList& getObstacles() const { return obstacles_; }
    const std::vector<Landmark>& getLandmarks() const { return landmarks_; }
    const std::vector<BuildingInfo>& getBuildings() const { return buildings_; }
    const std::vector<MapProp>& getProps() const { return props_; }
    const std::vector<RoadRect>& getRoads() const { return roads_; }
    const std::vector<Lawn>& getLawns() const { return lawns_; }

    // Draws grass, roads, crosswalks, and ground decals (before depth-sorted entities).
    void drawGround(sf::RenderTarget& target, const AssetManager* assets) const;

    // Draws a single prop using AssetManager (or a subtle fallback rectangle if texture missing).
    static void drawProp(sf::RenderTarget& target, const MapProp& prop, const AssetManager* assets);

    // Draws building entrance highlight zones and floating landmark/building nameplates cleanly.
    void drawLandmarkLabels(sf::RenderTarget& target, const sf::Font& font,
                            const BuildingInfo* highlighted = nullptr) const;

    // Legacy / fallback full-map draw (useful without AssetManager).
    void draw(sf::RenderTarget& target, const sf::Font& font, const AssetManager* assets = nullptr) const;

private:
    sf::FloatRect bounds_;
    RectList obstacles_;
    std::vector<Landmark> landmarks_;
    std::vector<BuildingInfo> buildings_;
    std::vector<MapProp> props_;
    std::vector<RoadRect> roads_;
    std::vector<Lawn> lawns_;

    // Grass geometry (lawns, soft colour patches, tufts) is built once and reused every frame.
    void buildGrassGeometry() const;
    mutable bool grassBuilt_ = false;
    mutable sf::VertexArray grassTriangles_{sf::Triangles};
    mutable sf::VertexArray grassTufts_{sf::Lines};
};

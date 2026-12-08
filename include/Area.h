// Area.h
// One playable scene: the campus exterior, or the inside of the EE department.
//
// Responsibilities
//   - owns the collision/world data (CampusMap: bounds, obstacles, landmarks)   [composition]
//   - owns its Doors (links to other areas) and named spawn points
//   - answers "which door is the player standing at?" and "where do I appear?"
// Not its job (kept elsewhere): drawing sprites, NPC behaviour, scene switching, the fade.
//
// Relationships
//   Game  --holds-->  Area (one per scene, looked up by id)
//   Area  --owns-->   CampusMap, Door*
//   Door  --names-->  another Area and one of its spawn points by ID only (no pointers)
// Because links are ids, a bad link is a data error; checkDoorLinks() finds them (used by tests).
//
// Window-free: no textures or fonts here, so it can be unit tested.
#pragma once
#include <map>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "CampusMap.h"
#include "Door.h"

class Area {
public:
    // Throws std::invalid_argument if id is empty.
    Area(std::string id, std::string displayName, CampusMap map);

    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    CampusMap& getMap() { return map_; }
    const CampusMap& getMap() const { return map_; }
    sf::FloatRect getBounds() const { return map_.getBounds(); }

    // Throws std::invalid_argument for a duplicate id or a trigger outside the area bounds.
    void addDoor(Door door);
    const std::vector<Door>& getDoors() const { return doors_; }

    // First door whose trigger touches the body, or nullptr.
    const Door* findDoorAt(const sf::FloatRect& body) const;

    // Throws std::invalid_argument for an empty/duplicate id or a position outside the bounds.
    void addSpawnPoint(const std::string& spawnId, sf::Vector2f position);
    bool hasSpawnPoint(const std::string& spawnId) const;
    sf::Vector2f getSpawnPoint(const std::string& spawnId) const;   // throws std::out_of_range
    // True when a hitbox centred on the spawn point fits on walkable ground.
    bool isSpawnWalkable(const std::string& spawnId, float hitboxWidth, float hitboxHeight) const;

private:
    std::string id_;
    std::string name_;
    CampusMap map_;
    std::vector<Door> doors_;
    std::map<std::string, sf::Vector2f> spawns_;
};

// Checks every door of every area: target area exists, target spawn exists and is walkable.
// Returns one readable message per problem (empty vector = all links are valid).
std::vector<std::string> checkDoorLinks(const std::vector<Area>& areas, float hitboxWidth, float hitboxHeight);

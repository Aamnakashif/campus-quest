// Door.h
// A trigger zone that links one Area to another (for example campus exterior <-> EE department).
// A Door only DESCRIBES the link; it never switches scenes itself. It refers to the target by
// id (strings), not by pointer, so two areas can have doors to each other without owning each
// other. Game (later) resolves the ids, runs the fade and moves the player.
#pragma once
#include <string>
#include <SFML/Graphics.hpp>

class Door {
public:
    // Throws std::invalid_argument if an id is empty or the trigger has no area.
    Door(std::string id, sf::FloatRect trigger, std::string targetAreaId, std::string targetSpawnId,
         std::string prompt = "Press E to enter");

    // True when the (feet) hitbox touches the trigger zone: the "Press E" prompt can be shown.
    bool isTriggeredBy(const sf::FloatRect& body) const { return trigger_.intersects(body); }

    const std::string& getId() const { return id_; }
    const sf::FloatRect& getTrigger() const { return trigger_; }
    const std::string& getTargetAreaId() const { return targetAreaId_; }
    const std::string& getTargetSpawnId() const { return targetSpawnId_; }   // spawn point inside the target area
    const std::string& getPrompt() const { return prompt_; }

private:
    std::string id_;
    sf::FloatRect trigger_;
    std::string targetAreaId_;
    std::string targetSpawnId_;
    std::string prompt_;
};

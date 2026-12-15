// AssetManager.h
// Loads and caches SFML textures so sprites share textures in memory.
// Demonstrates: encapsulation, resource management (RAII), and separation of assets from logic.
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>

class AssetManager {
public:
    AssetManager() = default;

    // Loads a texture from relativePath (trying "." and ".." prefixes) and stores it under key.
    // Returns false if the file cannot be found or loaded; never throws.
    bool loadTexture(const std::string& key, const std::string& relativePath, bool smooth = true);

    bool hasTexture(const std::string& key) const;

    // Returns pointer to loaded texture, or nullptr if key was not loaded.
    const sf::Texture* getTexture(const std::string& key) const;

    // Loads all available Campus Quest sprites from assets/. Returns count of failed loads.
    int loadCampusAssets();

    const std::string& getLastError() const { return lastError_; }

private:
    static std::string resolveAssetPath(const std::string& relativePath);

    std::unordered_map<std::string, sf::Texture> textures_;
    std::string lastError_;
};

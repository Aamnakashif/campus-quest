// AssetManager.h
// Finds the "assets" folder relative to the executable (not the current working directory),
// loads fonts and textures, and gives the path for files the game writes (best score).
// This is why the game still works when started by double-click from any folder.
#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <SFML/Graphics.hpp>

class AssetManager {
public:
    // Looks for an "assets" folder in startDir and up to 4 parent folders; if none is found,
    // the working directory is searched the same way (when searchWorkingDirectory is true).
    // Never throws: a missing assets folder is reported when something is actually loaded.
    explicit AssetManager(std::filesystem::path startDir = executableDirectory(),
                          bool searchWorkingDirectory = true);

    static std::filesystem::path executableDirectory();

    bool assetsFound() const { return found_; }
    const std::filesystem::path& root() const { return root_; }   // folder that contains "assets"

    // e.g. assetPath("fonts/font.ttf") -> <root>/assets/fonts/font.ttf
    std::filesystem::path assetPath(const std::string& relative) const;

    // Writable data next to the executable, e.g. saveFilePath("best_score.txt").
    static std::filesystem::path saveFilePath(const std::string& fileName);

    // Project font first, then common system fonts. Returns false if nothing could be loaded.
    bool loadFont(sf::Font& font) const;

    // Cached texture (nearest-neighbour filtering for pixel art).
    // Throws std::runtime_error with the full path if the file is missing or invalid.
    const sf::Texture& texture(const std::string& relative);

private:
    static bool findAssetsFrom(std::filesystem::path dir, std::filesystem::path& rootOut);

    std::filesystem::path root_;
    bool found_;
    std::map<std::string, sf::Texture> textures_;
};

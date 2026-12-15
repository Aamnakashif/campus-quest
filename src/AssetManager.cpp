// AssetManager.cpp
#include "AssetManager.h"
#include <filesystem>
#include <vector>

std::string AssetManager::resolveAssetPath(const std::string& relativePath) {
    if (std::filesystem::exists(relativePath)) {
        return relativePath;
    }
    const std::string parentPath = "../" + relativePath;
    if (std::filesystem::exists(parentPath)) {
        return parentPath;
    }
    return {};
}

bool AssetManager::loadTexture(const std::string& key, const std::string& relativePath, bool smooth) {
    const std::string resolved = resolveAssetPath(relativePath);
    if (resolved.empty()) {
        lastError_ = "Missing asset: " + relativePath;
        return false;
    }
    sf::Texture tex;
    if (!tex.loadFromFile(resolved)) {
        lastError_ = "Failed to load texture: " + resolved;
        return false;
    }
    tex.setSmooth(smooth);
    textures_[key] = std::move(tex);
    return true;
}

bool AssetManager::hasTexture(const std::string& key) const {
    return textures_.find(key) != textures_.end();
}

const sf::Texture* AssetManager::getTexture(const std::string& key) const {
    const auto it = textures_.find(key);
    if (it == textures_.end()) {
        return nullptr;
    }
    return &it->second;
}

int AssetManager::loadCampusAssets() {
    struct Entry {
        const char* key;
        const char* path;
    };
    const std::vector<Entry> entries = {
        {"hero_walk",       "assets/characters/comsats_hero-walk-sheet_alpha.png"},
        {"hero_dirs",       "assets/characters/comsats_hero-directions_alpha.png"},
        {"hero_portrait",   "assets/characters/comsats_hero-portrait_alpha.png"},
        {"main_gate",       "assets/landmarks/comsats_gate-main_alpha (1).png"},
        {"logo_roundabout", "assets/landmarks/comsats_logo-roundabout_alpha.png"},
        {"mosque",          "assets/landmarks/comsats_mosque-v1_alpha.png"},
        {"ee_department",   "assets/buildings/comsats_candidate-1_alpha.png"},
        {"physics_block",   "assets/buildings/comsats_physics-block-v1_alpha.png"},
        {"cs_block",        "assets/buildings/comsats_cs-block-45deg_alpha.png"},
        {"faculty_1",       "assets/buildings/comsats_faculty-block1-45deg_alpha.png"},
        {"faculty_2",       "assets/buildings/comsats_faculty-block2-45deg_alpha.png"},
        {"student_centre",  "assets/buildings/old_cafe_45deg_alpha.png"},
        {"library",         "assets/buildings/comsats_library-building-v2_alpha.png"},
        {"solar_parking",   "assets/landmarks/comsats_solar-parking-shed_alpha.png"},
        {"stairs_front",    "assets/buildings/comsats_physics-ee-stairs-front_alpha.png"},
        {"big_lawn",        "assets/environment/comsats_big-lawn-meadow_alpha.png"},
        {"ee_lawn",         "assets/environment/comsats_ee-lawn-compound_alpha.png"},
        {"central_gardens", "assets/environment/comsats_central-garden-beds_alpha.png"},
        {"trees_pack",      "assets/environment/comsats_right-trees-pack_alpha.png"},
        {"props_pack",      "assets/environment/comsats_garden-props-pack_alpha.png"},
        {"map_board",       "assets/environment/comsats_campus-map-board_alpha.png"},
        {"shelter_fence",   "assets/environment/comsats_right-shelter-fence_alpha.png"},
        {"items_gear",      "assets/items/comsats_collectibles-campus-gear_alpha.png"},
        {"menu_map",        "assets/ui/comsats_full-map-topview-v1_alpha.png"},
        {"lush_trees",      "assets/environment/comsats_cafes-and-lush-trees_alpha.png"},
        {"items_tools",     "assets/items/comsats_collectibles-tools-clues_alpha.png"},
        {"npc_pair_1",      "assets/characters/comsats_npc-pair-1_alpha.png"},
        {"npc_pair_2",      "assets/characters/comsats_npc-pair-2_alpha.png"},
        {"npc_pair_3",      "assets/characters/comsats_npc-pair-3_alpha.png"},
        {"npc_pair_4",      "assets/characters/comsats_npc-pair-4_alpha.png"},
        {"npc_pair_5",      "assets/characters/comsats_npc-pair-5_alpha.png"},
    };

    int failed = 0;
    for (const auto& e : entries) {
        if (!loadTexture(e.key, e.path)) {
            ++failed;
        }
    }
    return failed;
}

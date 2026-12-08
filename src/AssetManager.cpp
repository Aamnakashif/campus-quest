// AssetManager.cpp
#include "AssetManager.h"
#include <stdexcept>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace fs = std::filesystem;

fs::path AssetManager::executableDirectory() {
#ifdef _WIN32
    std::vector<wchar_t> buffer(1024);
    for (;;) {
        const DWORD n = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (n == 0) break;
        if (n < buffer.size()) {
            return fs::path(std::wstring(buffer.data(), n)).parent_path();
        }
        if (buffer.size() > 32768) break;
        buffer.resize(buffer.size() * 2);   // path was truncated, try a bigger buffer
    }
#elif defined(__linux__)
    std::error_code ec;
    const fs::path exe = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) return exe.parent_path();
#endif
    std::error_code ec2;
    const fs::path cwd = fs::current_path(ec2);
    return ec2 ? fs::path(".") : cwd;
}

bool AssetManager::findAssetsFrom(fs::path dir, fs::path& rootOut) {
    std::error_code ec;
    for (int level = 0; level <= 4 && !dir.empty(); ++level) {
        if (fs::is_directory(dir / "assets", ec)) {
            rootOut = dir;
            return true;
        }
        const fs::path parent = dir.parent_path();
        if (parent == dir) break;
        dir = parent;
    }
    return false;
}

AssetManager::AssetManager(fs::path startDir, bool searchWorkingDirectory) : root_(startDir), found_(false) {
    if (findAssetsFrom(startDir, root_)) {
        found_ = true;
        return;
    }
    if (searchWorkingDirectory) {
        std::error_code ec;
        const fs::path cwd = fs::current_path(ec);
        if (!ec && findAssetsFrom(cwd, root_)) {
            found_ = true;
        }
    }
}

fs::path AssetManager::assetPath(const std::string& relative) const {
    return root_ / "assets" / relative;
}

fs::path AssetManager::saveFilePath(const std::string& fileName) {
    return executableDirectory() / fileName;
}

bool AssetManager::loadFont(sf::Font& font) const {
    std::vector<fs::path> candidates = {
        assetPath("fonts/font.ttf"),
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/Library/Fonts/Arial.ttf",
    };
    std::error_code ec;
    for (const fs::path& path : candidates) {
        if (!fs::exists(path, ec)) {
            continue;   // skip silently so SFML does not print errors for missing candidates
        }
        if (font.loadFromFile(path.string())) {
            return true;
        }
    }
    return false;
}

const sf::Texture& AssetManager::texture(const std::string& relative) {
    const auto cached = textures_.find(relative);
    if (cached != textures_.end()) {
        return cached->second;
    }
    const fs::path path = assetPath(relative);
    std::error_code ec;
    if (!fs::exists(path, ec)) {
        throw std::runtime_error("Missing asset: " + path.string());
    }
    sf::Texture loaded;
    if (!loaded.loadFromFile(path.string())) {
        throw std::runtime_error("Could not load image: " + path.string());
    }
    loaded.setSmooth(false);   // pixel art must not be blurred
    return textures_.emplace(relative, std::move(loaded)).first->second;
}

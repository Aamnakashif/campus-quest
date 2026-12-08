// test_logic.cpp - simple unit tests (no test framework needed, no window needed)
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <set>
#include <stdexcept>
#include "Area.h"
#include "AssetManager.h"
#include "Camera.h"
#include "CampusMap.h"
#include "GameConfig.h"
#include "LevelData.h"
#include "Player.h"
#include "PointItem.h"
#include "ScoreManager.h"
#include "TimeBonus.h"

static int g_failed = 0;
static int g_total = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_total;                                                               \
        if (!(cond)) {                                                           \
            ++g_failed;                                                          \
            std::cout << "  FAIL  line " << __LINE__ << ": " #cond << std::endl; \
        }                                                                        \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                               \
    do {                                                                         \
        ++g_total;                                                               \
        bool threw = false;                                                      \
        try { expr; } catch (const ExType&) { threw = true; }                    \
        if (!threw) {                                                            \
            ++g_failed;                                                          \
            std::cout << "  FAIL  line " << __LINE__ << ": expected " #ExType << std::endl; \
        }                                                                        \
    } while (0)

// A fake game used so collectibles can be tested without opening a window.
class MockContext : public IGameContext {
public:
    int score = 0;
    float time = 0.f;
    std::string lastMessage;
    void addScore(int p) override { score += p; }
    void addTime(float s) override { time += s; }
    void showMessage(const std::string& t) override { lastMessage = t; }
};

static void writeFile(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::trunc);
    out << text;
}

static void testCollectibles() {
    std::cout << "Collectibles\n";
    MockContext ctx;
    PointItem book("Book", sf::Vector2f(100.f, 100.f), 10);
    TimeBonus watch("Watch", sf::Vector2f(200.f, 200.f), 7.f);

    CHECK(!book.isCollected());
    CHECK(book.isRequired());
    CHECK(!watch.isRequired());

    CHECK(book.collect(ctx));         // first time works
    CHECK(book.isCollected());
    CHECK(ctx.score == 10);
    CHECK(!book.collect(ctx));        // second time does nothing
    CHECK(ctx.score == 10);

    CHECK(watch.collect(ctx));
    CHECK(ctx.time == 7.f);
    CHECK(!watch.collect(ctx));
    CHECK(ctx.time == 7.f);
    CHECK(ctx.score == 10);           // time bonus never changes score

    // polymorphism through the base class pointer
    std::unique_ptr<Collectible> base = std::make_unique<PointItem>("Cup", sf::Vector2f(0.f, 0.f), 5);
    base->collect(ctx);
    CHECK(ctx.score == 15);

    CHECK_THROWS(PointItem("Bad", sf::Vector2f(0.f, 0.f), 0), std::invalid_argument);
    CHECK_THROWS(PointItem("Bad", sf::Vector2f(0.f, 0.f), -3), std::invalid_argument);
    CHECK_THROWS(TimeBonus("Bad", sf::Vector2f(0.f, 0.f), 0.f), std::invalid_argument);
}

static void testScoreManager() {
    std::cout << "ScoreManager\n";
    const std::string path = "test_best_score.tmp";
    std::remove(path.c_str());

    ScoreManager sm(path);
    sm.loadBestScore();                       // file missing -> 0, no error
    CHECK(sm.getBestScore() == 0);
    CHECK(sm.getLastError().empty());

    sm.addPoints(10);
    sm.addPoints(5);
    CHECK(sm.getScore() == 15);
    CHECK_THROWS(sm.addPoints(-1), std::invalid_argument);

    CHECK(sm.saveBestIfNeeded());             // 15 > 0 -> new best
    CHECK(sm.isNewBest());
    CHECK(sm.getBestScore() == 15);

    ScoreManager again(path);                 // best score survives "restart"
    again.loadBestScore();
    CHECK(again.getBestScore() == 15);

    again.resetScore();
    again.addPoints(10);
    CHECK(!again.saveBestIfNeeded());         // 10 < 15 -> not a new best
    CHECK(again.getBestScore() == 15);

    writeFile(path, "not a number");          // damaged file must not crash the game
    ScoreManager broken(path);
    broken.loadBestScore();
    CHECK(broken.getBestScore() == 0);
    CHECK(!broken.getLastError().empty());

    writeFile(path, "-5");                    // negative is also invalid
    ScoreManager negative(path);
    negative.loadBestScore();
    CHECK(negative.getBestScore() == 0);
    CHECK(!negative.getLastError().empty());

    ScoreManager unwritable("/nonexistent_folder_xyz/best.txt");   // cannot write -> no crash
    unwritable.addPoints(5);
    CHECK(unwritable.saveBestIfNeeded());     // kept in memory
    CHECK(unwritable.getBestScore() == 5);
    CHECK(!unwritable.getLastError().empty());

    std::remove(path.c_str());
}

static void testMapAndPlayer() {
    std::cout << "CampusMap and Player\n";
    CampusMap map(sf::FloatRect(0.f, 0.f, 200.f, 200.f));
    map.addObstacle(sf::FloatRect(100.f, 0.f, 20.f, 200.f));   // wall in the middle

    CHECK(map.isWalkable(sf::FloatRect(10.f, 10.f, 20.f, 20.f)));
    CHECK(!map.isWalkable(sf::FloatRect(-5.f, 10.f, 20.f, 20.f)));    // outside left
    CHECK(!map.isWalkable(sf::FloatRect(190.f, 10.f, 20.f, 20.f)));   // outside right
    CHECK(!map.isWalkable(sf::FloatRect(95.f, 10.f, 20.f, 20.f)));    // touches wall

    Player p(sf::Vector2f(50.f, 50.f), 100.f, 20.f);
    p.move(sf::Vector2f(1.f, 0.f), 0.1f, map);                         // 10 px right
    CHECK(p.getPosition().x > 59.9f && p.getPosition().x < 60.1f);

    for (int i = 0; i < 200; ++i) p.move(sf::Vector2f(1.f, 0.f), 0.05f, map);   // walk into wall
    CHECK(p.getBounds().left + p.getBounds().width <= 100.f);          // stopped at wall

    float yBefore = p.getPosition().y;
    p.move(sf::Vector2f(1.f, 1.f), 0.1f, map);                         // slides down along wall
    CHECK(p.getPosition().y > yBefore);

    for (int i = 0; i < 500; ++i) p.move(sf::Vector2f(-1.f, -1.f), 0.05f, map); // map edges
    CHECK(map.isWalkable(p.getBounds()));

    CHECK_THROWS(Player(sf::Vector2f(0.f, 0.f), 0.f), std::invalid_argument);
    CHECK_THROWS(p.setSpeed(-1.f), std::invalid_argument);
}

static void testDefaultLevel() {
    std::cout << "Default level data\n";
    CampusMap map = CampusMap::createDefaultCampus();
    CHECK(map.getLandmarks().size() == 6);

    CHECK(map.getBounds().width > GameConfig::VIEW_WIDTH && map.getBounds().height > GameConfig::VIEW_HEIGHT);
    Player player(LevelData::PLAYER_START, GameConfig::PLAYER_SPEED, GameConfig::PLAYER_HITBOX_W, GameConfig::PLAYER_HITBOX_H);
    CHECK(map.isWalkable(player.getBounds()));            // start is on open ground

    auto items = LevelData::makeDefaultCollectibles();
    CHECK(items.size() == 10);
    int required = 0;
    std::set<std::pair<int,int>> goals;
    for (const auto& item : items) {
        CHECK(map.isWalkable(item->getBounds()));         // no item is hidden inside a wall
        if (item->isRequired()) ++required;
    }
    CHECK(required == 8);

    // Flood-fill on a 4 px grid: every item must be REACHABLE from the start.
    const float cell = 4.f;
    const int W = static_cast<int>(map.getBounds().width / cell);
    const int H = static_cast<int>((map.getBounds().top + map.getBounds().height) / cell);
    auto walkable = [&](int cx, int cy) {
        Player probe(sf::Vector2f(cx * cell, cy * cell), GameConfig::PLAYER_SPEED, GameConfig::PLAYER_HITBOX_W, GameConfig::PLAYER_HITBOX_H);
        return map.isWalkable(probe.getBounds());
    };
    std::vector<std::vector<bool>> seen(H + 1, std::vector<bool>(W + 1, false));
    std::queue<std::pair<int,int>> q;
    const int sx = static_cast<int>(LevelData::PLAYER_START.x / cell);
    const int sy = static_cast<int>(LevelData::PLAYER_START.y / cell);
    q.push({sx, sy});
    seen[sy][sx] = true;
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        const int dx[4] = {1, -1, 0, 0};
        const int dy[4] = {0, 0, 1, -1};
        for (int k = 0; k < 4; ++k) {
            int nx = x + dx[k], ny = y + dy[k];
            if (nx < 0 || ny < 0 || nx > W || ny > H || seen[ny][nx]) continue;
            if (!walkable(nx, ny)) continue;
            seen[ny][nx] = true;
            q.push({nx, ny});
        }
    }
    for (const auto& item : items) {
        const int ix = static_cast<int>(item->getPosition().x / cell);
        const int iy = static_cast<int>(item->getPosition().y / cell);
        CHECK(seen[iy][ix]);
    }
}

static void testCamera() {
    std::cout << "Camera\n";
    const sf::Vector2f view(GameConfig::VIEW_WIDTH, GameConfig::VIEW_HEIGHT);
    Camera cam(view, sf::FloatRect(0.f, 0.f, 1024.f, 768.f), 8.f);

    cam.snapTo(sf::Vector2f(0.f, 0.f));                    // clamped at the top-left corner
    CHECK(cam.getCenter().x == GameConfig::VIEW_WIDTH / 2.f && cam.getCenter().y == GameConfig::VIEW_HEIGHT / 2.f);
    cam.snapTo(sf::Vector2f(5000.f, 5000.f));              // clamped at the bottom-right corner
    CHECK(cam.getCenter().x == 1024.f - GameConfig::VIEW_WIDTH / 2.f && cam.getCenter().y == 768.f - GameConfig::VIEW_HEIGHT / 2.f);
    cam.snapTo(sf::Vector2f(512.f, 384.f));                // free in the middle
    CHECK(cam.getCenter().x == 512.f && cam.getCenter().y == 384.f);

    cam.snapTo(sf::Vector2f(300.f, 300.f));
    cam.update(sf::Vector2f(400.f, 300.f), 1.f / 60.f);    // moves toward the target, no overshoot
    CHECK(cam.getCenter().x > 300.f && cam.getCenter().x < 400.f);
    for (int i = 0; i < 180; ++i) cam.update(sf::Vector2f(400.f, 300.f), 1.f / 60.f);
    CHECK(std::fabs(cam.getCenter().x - 400.f) <= 0.5f);   // converges (within pixel snapping)

    cam.snapTo(sf::Vector2f(300.f, 300.f));
    cam.update(sf::Vector2f(900.f, 300.f), 0.f);           // dt = 0 does nothing
    CHECK(cam.getCenter().x == 300.f);

    cam.update(sf::Vector2f(333.3f, 301.7f), 0.016f);      // centre is always a whole pixel
    CHECK(cam.getCenter().x == std::round(cam.getCenter().x));
    CHECK(cam.getCenter().y == std::round(cam.getCenter().y));

    for (float x = -100.f; x <= 1200.f; x += 97.f) {       // view never leaves the world
        cam.snapTo(sf::Vector2f(x, x * 0.7f));
        const sf::FloatRect v = cam.getVisibleArea();
        CHECK(v.left >= 0.f && v.top >= 0.f && v.left + v.width <= 1024.f && v.top + v.height <= 768.f);
    }

    Camera small(view, sf::FloatRect(0.f, 0.f, 200.f, 100.f), 8.f);   // world smaller than view
    small.snapTo(sf::Vector2f(0.f, 0.f));
    CHECK(small.getCenter().x == 100.f && small.getCenter().y == 50.f);

    cam.setWorldBounds(sf::FloatRect(0.f, 0.f, 600.f, 500.f));         // re-clamps after a map change
    CHECK(cam.getVisibleArea().left + cam.getVisibleArea().width <= 600.f);

    {   // the world viewport sits below the HUD bar and is exactly zoom x the view size in screen pixels
        const float hudRatio = GameConfig::HUD_HEIGHT / static_cast<float>(GameConfig::WINDOW_HEIGHT);
        cam.setViewport(sf::FloatRect(0.f, hudRatio, 1.f, 1.f - hudRatio));
        const sf::FloatRect vp = cam.getView().getViewport();
        CHECK(vp.top * GameConfig::WINDOW_HEIGHT == GameConfig::HUD_HEIGHT);
        CHECK(vp.height * GameConfig::WINDOW_HEIGHT == GameConfig::VIEW_HEIGHT * GameConfig::VIEW_ZOOM);
        CHECK(vp.width * GameConfig::WINDOW_WIDTH == GameConfig::VIEW_WIDTH * GameConfig::VIEW_ZOOM);
    }

    CHECK_THROWS(Camera(sf::Vector2f(0.f, 100.f), sf::FloatRect(0.f, 0.f, 10.f, 10.f)), std::invalid_argument);
    CHECK_THROWS(Camera(view, sf::FloatRect(0.f, 0.f, 10.f, 10.f), 0.f), std::invalid_argument);
}

static void testAssetManager() {
    std::cout << "AssetManager\n";
    namespace fs = std::filesystem;
    const fs::path tmp = fs::temp_directory_path() / "campus_quest_asset_test";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp / "build" / "release", ec);

    {   // no assets folder anywhere: not found, but no crash and loading reports a clear error
        AssetManager none(tmp / "build" / "release", false);
        CHECK(!none.assetsFound());
        CHECK_THROWS(none.texture("tiles/grass.png"), std::runtime_error);
    }

    fs::create_directories(tmp / "assets" / "fonts", ec);
    AssetManager am(tmp / "build" / "release", false);                 // exe in build/release, assets two levels up
    CHECK(am.assetsFound());
    CHECK(fs::equivalent(am.root(), tmp));
    CHECK(am.assetPath("fonts/font.ttf").lexically_normal() ==
          (tmp / "assets" / "fonts" / "font.ttf").lexically_normal());
    CHECK_THROWS(am.texture("missing.png"), std::runtime_error);

    CHECK(fs::exists(AssetManager::executableDirectory()));
    CHECK(AssetManager::saveFilePath("best_score.txt").filename() == "best_score.txt");

    fs::remove_all(tmp, ec);
}

static void testFeetHitbox() {
    std::cout << "Player feet hitbox\n";
    CampusMap map(sf::FloatRect(0.f, 0.f, 400.f, 400.f));
    map.addObstacle(sf::FloatRect(100.f, 100.f, 100.f, 40.f));          // a "building base": y 100..140

    Player p(sf::Vector2f(150.f, 200.f), 100.f, GameConfig::PLAYER_HITBOX_W, GameConfig::PLAYER_HITBOX_H);
    const sf::FloatRect hit = p.getBounds();
    const sf::FloatRect fig = p.getSpriteBounds();
    CHECK(hit.width == 12.f && hit.height == 8.f);                       // not a square
    CHECK(fig.height > hit.height && fig.width >= hit.width);            // figure is taller than the feet box
    CHECK(fig.top + fig.height == hit.top + hit.height);                 // figure bottom == hitbox bottom (feet)
    CHECK(p.getFeetPosition().y == hit.top + hit.height);                // feet point is the hitbox bottom
    CHECK(p.getFeetPosition().x == p.getPosition().x);                   // and horizontally centred
    CHECK(p.getSortY() == p.getFeetPosition().y);                        // depth key is the feet
    CHECK(hit.top > fig.top + fig.height / 2.f);                         // hitbox sits in the LOWER half

    // Walking up under the building base: blocked by the FEET, so the head/body may overlap the
    // base area visually, but the feet never enter it.
    for (int i = 0; i < 200; ++i) p.move(sf::Vector2f(0.f, -1.f), 0.02f, map);
    CHECK(p.getBounds().top >= 140.f);                                   // feet stop at the base's lower edge
    CHECK(p.getBounds().top < 141.f);                                    // ... and got right up to it
    CHECK(p.getSpriteBounds().top < 140.f);                              // body overlaps the building rows (walks "in front")

    // An obstacle above the feet but inside the figure's height does not block movement.
    CampusMap tall(sf::FloatRect(0.f, 0.f, 400.f, 400.f));
    tall.addObstacle(sf::FloatRect(140.f, 185.f, 20.f, 10.f));           // y 185..195: inside the figure (180..204), above the feet (196..204)
    Player q(sf::Vector2f(150.f, 200.f), 100.f, 12.f, 8.f);
    CHECK(q.getSpriteBounds().intersects(sf::FloatRect(140.f, 185.f, 20.f, 10.f)));
    CHECK(!q.getBounds().intersects(sf::FloatRect(140.f, 185.f, 20.f, 10.f)));
    CHECK(tall.isWalkable(q.getBounds()));

    CHECK_THROWS(Player(sf::Vector2f(0.f, 0.f), 100.f, 10.f, -1.f), std::invalid_argument);
    CHECK_THROWS(q.setSpriteSize(sf::Vector2f(0.f, 10.f)), std::invalid_argument);
    Player square(sf::Vector2f(0.f, 0.f), 100.f, 20.f);                  // old call style still works: square
    CHECK(square.getBounds().width == 20.f && square.getBounds().height == 20.f);
}

static void testAreaAndDoor() {
    std::cout << "Area and Door\n";
    CHECK_THROWS(Door("", sf::FloatRect(0.f, 0.f, 10.f, 10.f), "a", "s"), std::invalid_argument);
    CHECK_THROWS(Door("d", sf::FloatRect(0.f, 0.f, 0.f, 10.f), "a", "s"), std::invalid_argument);
    CHECK_THROWS(Area("", "x", CampusMap(sf::FloatRect(0.f, 0.f, 10.f, 10.f))), std::invalid_argument);

    CampusMap outerMap(sf::FloatRect(0.f, 0.f, 800.f, 600.f));
    outerMap.addObstacle(sf::FloatRect(100.f, 100.f, 200.f, 120.f));    // the department building
    Area outer("campus", "Campus", outerMap);
    CampusMap innerMap(sf::FloatRect(0.f, 0.f, 320.f, 240.f));
    innerMap.addObstacle(sf::FloatRect(0.f, 0.f, 320.f, 40.f));         // back wall
    Area inner("ee_inside", "EE Department", innerMap);

    outer.addDoor(Door("ee_door", sf::FloatRect(180.f, 220.f, 40.f, 12.f), "ee_inside", "entrance"));
    inner.addDoor(Door("exit", sf::FloatRect(140.f, 220.f, 40.f, 12.f), "campus", "ee_front", "Press E to leave"));
    outer.addSpawnPoint("ee_front", sf::Vector2f(200.f, 250.f));
    inner.addSpawnPoint("entrance", sf::Vector2f(160.f, 200.f));

    CHECK(outer.getDoors().size() == 1 && inner.getDoors().size() == 1);
    CHECK(outer.getId() == "campus" && inner.getName() == "EE Department");

    const sf::FloatRect atDoor(194.f, 224.f, 12.f, 8.f);                // player's feet on the door zone
    const sf::FloatRect away(500.f, 400.f, 12.f, 8.f);
    CHECK(outer.findDoorAt(atDoor) != nullptr);
    CHECK(outer.findDoorAt(atDoor)->getTargetAreaId() == "ee_inside");
    CHECK(outer.findDoorAt(atDoor)->getPrompt() == "Press E to enter");
    CHECK(outer.findDoorAt(away) == nullptr);

    CHECK(outer.hasSpawnPoint("ee_front") && !outer.hasSpawnPoint("nope"));
    CHECK(outer.getSpawnPoint("ee_front").y == 250.f);
    CHECK_THROWS(outer.getSpawnPoint("nope"), std::out_of_range);
    CHECK_THROWS(outer.addSpawnPoint("ee_front", sf::Vector2f(1.f, 1.f)), std::invalid_argument);   // duplicate
    CHECK_THROWS(outer.addSpawnPoint("far", sf::Vector2f(5000.f, 1.f)), std::invalid_argument);     // outside
    CHECK_THROWS(outer.addDoor(Door("ee_door", sf::FloatRect(0.f, 0.f, 5.f, 5.f), "x", "y")), std::invalid_argument);
    CHECK_THROWS(outer.addDoor(Door("far", sf::FloatRect(900.f, 0.f, 5.f, 5.f), "x", "y")), std::invalid_argument);

    std::vector<Area> world{outer, inner};
    CHECK(checkDoorLinks(world, GameConfig::PLAYER_HITBOX_W, GameConfig::PLAYER_HITBOX_H).empty());   // data is consistent

    // the checker really catches mistakes
    Area broken("broken", "Broken", CampusMap(sf::FloatRect(0.f, 0.f, 100.f, 100.f)));
    broken.addDoor(Door("a", sf::FloatRect(0.f, 0.f, 10.f, 10.f), "missing_area", "s"));
    broken.addDoor(Door("b", sf::FloatRect(20.f, 0.f, 10.f, 10.f), "campus", "missing_spawn"));
    outer.addSpawnPoint("in_wall", sf::Vector2f(150.f, 150.f));                                        // inside the building
    broken.addDoor(Door("c", sf::FloatRect(40.f, 0.f, 10.f, 10.f), "campus", "in_wall"));
    std::vector<Area> bad{outer, inner, broken};
    CHECK(checkDoorLinks(bad, 12.f, 8.f).size() == 3);
}

static void testExpandedWorld() {
    std::cout << "Expanded world\n";
    // a campus 6x larger than the view in each direction still works with Camera and Player
    CampusMap big(sf::FloatRect(0.f, 0.f, 3200.f, 2400.f));
    big.addObstacle(sf::FloatRect(1000.f, 1000.f, 300.f, 200.f));
    Camera cam(sf::Vector2f(GameConfig::VIEW_WIDTH, GameConfig::VIEW_HEIGHT), big.getBounds());
    Player p(sf::Vector2f(100.f, 100.f), GameConfig::PLAYER_SPEED, GameConfig::PLAYER_HITBOX_W, GameConfig::PLAYER_HITBOX_H);
    for (int i = 0; i < 4000; ++i) {                                     // walk diagonally for a long time
        p.move(sf::Vector2f(1.f, 0.7f), 1.f / 60.f, big);
        cam.update(p.getPosition(), 1.f / 60.f);
    }
    CHECK(big.isWalkable(p.getBounds()));
    const sf::FloatRect v = cam.getVisibleArea();
    CHECK(v.left >= 0.f && v.top >= 0.f && v.left + v.width <= 3200.f && v.top + v.height <= 2400.f);
    cam.snapTo(sf::Vector2f(3200.f, 2400.f));
    CHECK(cam.getCenter().x == 3200.f - GameConfig::VIEW_WIDTH / 2.f);
    CHECK(cam.getCenter().y == 2400.f - GameConfig::VIEW_HEIGHT / 2.f);
}

int main() {
    testCollectibles();
    testScoreManager();
    testMapAndPlayer();
    testDefaultLevel();
    testCamera();
    testAssetManager();
    testFeetHitbox();
    testAreaAndDoor();
    testExpandedWorld();
    std::cout << "\n" << (g_total - g_failed) << " / " << g_total << " checks passed\n";
    return g_failed == 0 ? 0 : 1;
}

// CampusMap.cpp
#include "CampusMap.h"
#include "AssetManager.h"
#include "LevelData.h"
#include "RandomSpawnManager.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <random>

namespace {

// Preserves exact texture aspect ratio when width is specified.
sf::Vector2f aspectSize(float targetWidth, float natW, float natH) {
    return sf::Vector2f(targetWidth, std::round(targetWidth * (natH / natW)));
}

void drawRect(sf::RenderTarget& target, const sf::FloatRect& area,
              sf::Color fill, sf::Color outline = sf::Color::Transparent,
              float outlineThickness = 0.f) {
    sf::RectangleShape shape(sf::Vector2f(area.width, area.height));
    shape.setPosition(area.left, area.top);
    shape.setFillColor(fill);
    if (outlineThickness > 0.f) {
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(outlineThickness);
    }
    target.draw(shape);
}

void drawAsphaltTexture(sf::RenderTarget& target, const sf::FloatRect& area,
                        std::uint32_t seed) {
    // Small deterministic flecks create a subtle rough asphalt surface without
    // introducing a large bitmap texture or changing the campus geometry.
    const int fleckCount = std::max(10, static_cast<int>((area.width * area.height) / 6500.f));
    for (int i = 0; i < fleckCount; ++i) {
        seed = seed * 1664525u + 1013904223u;
        const float x = area.left + 3.f + static_cast<float>(seed % 1000u) / 1000.f *
                                      std::max(1.f, area.width - 6.f);
        seed = seed * 1664525u + 1013904223u;
        const float y = area.top + 3.f + static_cast<float>(seed % 1000u) / 1000.f *
                                      std::max(1.f, area.height - 6.f);
        const sf::Uint8 alpha = static_cast<sf::Uint8>(10u + seed % 17u);
        drawRect(target, sf::FloatRect(x, y, 1.5f + static_cast<float>(seed % 3u), 1.f),
                 sf::Color(210, 214, 216, alpha));
    }
}

void drawDirectionalArrow(sf::RenderTarget& target, sf::Vector2f center,
                          bool horizontal, bool forward) {
    const float length = 20.f;
    const float halfWidth = 7.f;
    sf::ConvexShape arrow(3);
    if (horizontal) {
        const float tipX = center.x + (forward ? length : -length) * 0.5f;
        const float baseX = center.x - (forward ? length : -length) * 0.5f;
        arrow.setPoint(0, sf::Vector2f(tipX, center.y));
        arrow.setPoint(1, sf::Vector2f(baseX, center.y - halfWidth));
        arrow.setPoint(2, sf::Vector2f(baseX, center.y + halfWidth));
    } else {
        const float tipY = center.y + (forward ? length : -length) * 0.5f;
        const float baseY = center.y - (forward ? length : -length) * 0.5f;
        arrow.setPoint(0, sf::Vector2f(center.x, tipY));
        arrow.setPoint(1, sf::Vector2f(center.x - halfWidth, baseY));
        arrow.setPoint(2, sf::Vector2f(center.x + halfWidth, baseY));
    }
    arrow.setFillColor(sf::Color(245, 247, 242, 210));
    target.draw(arrow);
}

void drawAsphaltRoad(sf::RenderTarget& target, const RoadRect& rd) {
    const bool horizontal = rd.area.width >= rd.area.height;
    const float curb = rd.curbed ? 5.f : 2.f;
    const float sidewalk = rd.curbed ? 9.f : 0.f;
    const sf::Color curbColor(102, 108, 113);
    const sf::Color sidewalkColor(166, 171, 173);
    const sf::Color sidewalkHighlight(205, 208, 207, 130);
    const sf::Color asphalt(60, 66, 72);
    const sf::Color asphaltEdge(39, 44, 49);

    // Shadow, raised curb, and a narrow concrete sidewalk band around the road.
    drawRect(target, sf::FloatRect(rd.area.left - 3.f, rd.area.top + 4.f,
                                   rd.area.width + 6.f, rd.area.height + 6.f),
             sf::Color(18, 24, 28, 52));
    drawRect(target, rd.area, curbColor, sf::Color(57, 62, 66), 1.f);

    const sf::FloatRect sidewalkArea(rd.area.left + curb, rd.area.top + curb,
                                     std::max(1.f, rd.area.width - curb * 2.f),
                                     std::max(1.f, rd.area.height - curb * 2.f));
    drawRect(target, sidewalkArea, sidewalkColor);

    // Light sidewalk edge highlights make the road sit naturally in the grass.
    if (horizontal) {
        drawRect(target, sf::FloatRect(sidewalkArea.left, sidewalkArea.top,
                                       sidewalkArea.width, 2.f), sidewalkHighlight);
        drawRect(target, sf::FloatRect(sidewalkArea.left,
                                       sidewalkArea.top + sidewalkArea.height - 2.f,
                                       sidewalkArea.width, 2.f), sidewalkHighlight);
    } else {
        drawRect(target, sf::FloatRect(sidewalkArea.left, sidewalkArea.top,
                                       2.f, sidewalkArea.height), sidewalkHighlight);
        drawRect(target, sf::FloatRect(sidewalkArea.left + sidewalkArea.width - 2.f,
                                       sidewalkArea.top, 2.f, sidewalkArea.height),
                 sidewalkHighlight);
    }

    const sf::FloatRect asphaltArea(sidewalkArea.left + sidewalk,
                                    sidewalkArea.top + sidewalk,
                                    std::max(1.f, sidewalkArea.width - sidewalk * 2.f),
                                    std::max(1.f, sidewalkArea.height - sidewalk * 2.f));
    drawRect(target, asphaltArea, asphalt, asphaltEdge, 1.f);
    drawAsphaltTexture(target, asphaltArea,
                       static_cast<std::uint32_t>(std::abs(rd.area.left) * 31.f +
                                                  std::abs(rd.area.top) * 17.f +
                                                  rd.area.width * 7.f));

    if (!rd.marked || asphaltArea.width < 18.f || asphaltArea.height < 18.f) {
        return;
    }

    // Continuous white edge lines define the constructed carriageway.
    const sf::Color marking(242, 244, 239, 215);
    if (horizontal) {
        drawRect(target, sf::FloatRect(asphaltArea.left + 2.f, asphaltArea.top + 3.f,
                                       std::max(1.f, asphaltArea.width - 4.f), 2.f), marking);
        drawRect(target, sf::FloatRect(asphaltArea.left + 2.f,
                                       asphaltArea.top + asphaltArea.height - 5.f,
                                       std::max(1.f, asphaltArea.width - 4.f), 2.f), marking);

        // Dashed center line plus opposing directional arrows on longer roads.
        if (asphaltArea.width >= 220.f) {
            for (float x = asphaltArea.left + 26.f; x < asphaltArea.left + asphaltArea.width - 20.f; x += 62.f) {
                drawRect(target, sf::FloatRect(x, asphaltArea.top + asphaltArea.height / 2.f - 1.5f,
                                               30.f, 3.f), marking);
            }
            if (asphaltArea.width >= 420.f) {
                const float y = asphaltArea.top + asphaltArea.height * 0.30f;
                drawDirectionalArrow(target,
                                     sf::Vector2f(asphaltArea.left + asphaltArea.width * 0.30f, y),
                                     true, true);
                drawDirectionalArrow(target,
                                     sf::Vector2f(asphaltArea.left + asphaltArea.width * 0.70f,
                                                  asphaltArea.top + asphaltArea.height * 0.70f),
                                     true, false);
            }
        }
    } else {
        drawRect(target, sf::FloatRect(asphaltArea.left + 3.f, asphaltArea.top + 2.f,
                                       2.f, std::max(1.f, asphaltArea.height - 4.f)), marking);
        drawRect(target, sf::FloatRect(asphaltArea.left + asphaltArea.width - 5.f,
                                       asphaltArea.top + 2.f, 2.f,
                                       std::max(1.f, asphaltArea.height - 4.f)), marking);

        if (asphaltArea.height >= 220.f) {
            for (float y = asphaltArea.top + 26.f; y < asphaltArea.top + asphaltArea.height - 20.f; y += 62.f) {
                drawRect(target, sf::FloatRect(asphaltArea.left + asphaltArea.width / 2.f - 1.5f,
                                               y, 3.f, 30.f), marking);
            }
            if (asphaltArea.height >= 420.f) {
                drawDirectionalArrow(target,
                                     sf::Vector2f(asphaltArea.left + asphaltArea.width * 0.30f,
                                                  asphaltArea.top + asphaltArea.height * 0.30f),
                                     false, true);
                drawDirectionalArrow(target,
                                     sf::Vector2f(asphaltArea.left + asphaltArea.width * 0.70f,
                                                  asphaltArea.top + asphaltArea.height * 0.70f),
                                     false, false);
            }
        }
    }
}

void drawSidewalkPath(sf::RenderTarget& target, const RoadRect& rd) {
    const sf::Color sidewalk(183, 187, 184);
    const sf::Color edge(112, 119, 120);
    drawRect(target, sf::FloatRect(rd.area.left, rd.area.top + 3.f,
                                   rd.area.width, rd.area.height + 5.f),
             sf::Color(18, 24, 28, 34));
    drawRect(target, rd.area, sidewalk, edge, 1.f);

    const bool horizontal = rd.area.width >= rd.area.height;
    const sf::Color seam(85, 94, 96, 42);
    const float step = 26.f;
    if (horizontal) {
        for (float x = rd.area.left + step; x < rd.area.left + rd.area.width; x += step) {
            drawRect(target, sf::FloatRect(x, rd.area.top, 1.f, rd.area.height), seam);
        }
    } else {
        for (float y = rd.area.top + step; y < rd.area.top + rd.area.height; y += step) {
            drawRect(target, sf::FloatRect(rd.area.left, y, rd.area.width, 1.f), seam);
        }
    }
}

void drawPavedRoad(sf::RenderTarget& target, const RoadRect& rd) {
    if (rd.pedestrianOnly) {
        drawSidewalkPath(target, rd);
    } else {
        drawAsphaltRoad(target, rd);
    }
}

}  // namespace

CampusMap::CampusMap(const sf::FloatRect& bounds) : bounds_(bounds) {}

void CampusMap::addObstacle(const sf::FloatRect& rect) {
    obstacles_.push_back(rect);
}

void CampusMap::addLandmark(const Landmark& landmark) {
    landmarks_.push_back(landmark);
    if (landmark.blocksMovement) {
        obstacles_.push_back(landmark.area);
    }
}

void CampusMap::addBuilding(const BuildingInfo& building) {
    buildings_.push_back(building);
}

void CampusMap::addProp(const MapProp& prop) {
    props_.push_back(prop);
}

void CampusMap::addRoad(const RoadRect& road) {
    roads_.push_back(road);
}

void CampusMap::addLawn(const Lawn& lawn) {
    lawns_.push_back(lawn);
    grassBuilt_ = false;
}

Lawn CampusMap::makeLawn(sf::Vector2f centre, float radiusX, float radiusY, unsigned seed, sf::Color fill) {
    // An ellipse whose radius wobbles with three sine waves of different frequency. The result is a
    // smooth, organic, never-quite-symmetrical patch of grass (not a rectangle, not a perfect oval).
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> phase(0.f, 6.2831853f);
    std::uniform_real_distribution<float> amp(0.55f, 1.f);
    const float p1 = phase(rng), p2 = phase(rng), p3 = phase(rng), p4 = phase(rng);
    const float a1 = 0.13f * amp(rng), a2 = 0.09f * amp(rng), a3 = 0.05f * amp(rng), a4 = 0.03f * amp(rng);
    Lawn lawn;
    lawn.centre = centre;
    lawn.fill = fill;
    const int points = 44;
    for (int i = 0; i < points; ++i) {
        const float a = 6.2831853f * static_cast<float>(i) / static_cast<float>(points);
        const float wobble = 1.f + a1 * std::sin(2.f * a + p1) + a2 * std::sin(3.f * a + p2) +
                             a3 * std::sin(5.f * a + p3) + a4 * std::sin(8.f * a + p4);
        lawn.outline.emplace_back(centre.x + std::cos(a) * radiusX * wobble,
                                  centre.y + std::sin(a) * radiusY * wobble);
    }
    return lawn;
}

std::string CampusMap::describeLocation(sf::Vector2f point) const {
    // Nearest named place (distance to its rectangle) wins.
    struct Place { std::string name; sf::FloatRect area; };
    std::vector<Place> places;
    for (const BuildingInfo& b : buildings_) places.push_back({b.name, b.footprint});
    for (const Landmark& l : landmarks_) places.push_back({l.name, l.area});
    std::string best = "the campus";
    float bestDist = 1e9f;
    for (const Place& pl : places) {
        const float dx = std::max({pl.area.left - point.x, 0.f, point.x - (pl.area.left + pl.area.width)});
        const float dy = std::max({pl.area.top - point.y, 0.f, point.y - (pl.area.top + pl.area.height)});
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d < bestDist) { bestDist = d; best = pl.name; }
    }
    return (bestDist < 40.f ? "right beside the " : "near the ") + best;
}

bool CampusMap::isWalkable(const sf::FloatRect& area) const {
    const bool inside = area.left >= bounds_.left &&
                        area.top >= bounds_.top &&
                        area.left + area.width <= bounds_.left + bounds_.width &&
                        area.top + area.height <= bounds_.top + bounds_.height;
    if (!inside) {
        return false;
    }
    for (const sf::FloatRect& obstacle : obstacles_) {
        if (obstacle.intersects(area)) {
            return false;
        }
    }
    return true;
}

const BuildingInfo* CampusMap::findNearbyBuilding(sf::Vector2f point) const {
    for (const BuildingInfo& b : buildings_) {
        if (b.entranceZone.contains(point)) {
            return &b;
        }
    }
    return nullptr;
}

CampusMap CampusMap::createDefaultCampus() {
    // 2600 x 1500 COMSATS Islamabad campus layout grounded in the satellite map:
    // East = Main Gate -> Photo Chowk roundabout -> North: Mosque & Solar Parking,
    // Center = EE Lawn, Student Centre (Old Cafe), Big Lawn -> West: Junaid Zaidi Library,
    // South Academic Row = EE Dept (facing Photo Chowk/Main Road), Physics Block, CS Block,
    // South-West Institutional Row = Faculty Block 2 and Faculty Block 1.
    CampusMap map(sf::FloatRect(0.f, 0.f, 2600.f, 1500.f));

    const sf::Color roadFill(60, 66, 72);
    const sf::Color roadBorder(35, 40, 44);
    const sf::Color plazaFill(74, 80, 86);
    const sf::Color pathFill(183, 187, 184);
    const sf::Color pathBorder(112, 119, 120);

    // ---- Primary Campus Roads (interlocking brick pavers with curbed edges) ----
    // Main East-West Boulevard (Main Gate -> Photo Chowk)
    map.addRoad({sf::FloatRect(1750.f, 655.f, 850.f, 170.f), roadFill, roadBorder, true, false, true});
    // Photo Chowk Plaza Hub (connecting Main Blvd, North Loop, Central Lawn Path, and South Academic Road)
    map.addRoad({sf::FloatRect(1595.f, 555.f, 320.f, 340.f), plazaFill, roadBorder, false, false, false});
    // North Loop Road (Photo Chowk -> Mosque -> Solar Parking -> Library West Loop)
    map.addRoad({sf::FloatRect(1695.f, 250.f, 130.f, 355.f), roadFill, roadBorder, true, false, true});
    map.addRoad({sf::FloatRect(405.f,  250.f, 1420.f, 100.f), roadFill, roadBorder, true, false, true});
    map.addRoad({sf::FloatRect(405.f,  250.f,  95.f, 985.f), roadFill, roadBorder, true, false, true});
    // South Boulevard (Photo Chowk -> EE Dept -> Physics Block -> CS Block -> Library Loop)
    map.addRoad({sf::FloatRect(1720.f, 875.f, 115.f, 360.f), roadFill, roadBorder, true, false, true});
    map.addRoad({sf::FloatRect(405.f, 1135.f, 1430.f, 100.f), roadFill, roadBorder, true, false, true});
    // South-West Service Loop leading to the faculty blocks
    map.addRoad({sf::FloatRect(85.f,  1215.f, 1365.f,  60.f), pathFill, pathBorder, false, true, false});
    // New proper road network across the cleared cafeteria/administration plots:
    // one west-east road, with two junctions connecting it to the service loop
    // and the main south boulevard.
    map.addRoad({sf::FloatRect( 85.f, 1275.f, 730.f, 100.f), roadFill, roadBorder, true, false, true});
    map.addRoad({sf::FloatRect(335.f, 1215.f,  95.f,  60.f), roadFill, roadBorder, true, false, false});
    map.addRoad({sf::FloatRect(735.f, 1235.f,  80.f, 140.f), roadFill, roadBorder, true, false, false});

    // ---- Pedestrian Sidewalks & Entrance Aprons ----
    // Central Lawn Boulevard (Photo Chowk -> EE Lawn -> Big Lawn -> Library Plaza)
    map.addRoad({sf::FloatRect(495.f,  700.f, 1115.f, 75.f), pathFill, pathBorder, false, true, false});
    // South Academic North Promenade (between Lawns and South Buildings)
    map.addRoad({sf::FloatRect(495.f,  840.f, 1115.f, 65.f), pathFill, pathBorder, false, true, false});
    // North-South Cross Walks (connecting North Loop, Central Promenade, and South Road)
    map.addRoad({sf::FloatRect(1145.f, 350.f,   85.f, 490.f), pathFill, pathBorder, false, true, false});
    map.addRoad({sf::FloatRect(1335.f, 840.f,   65.f, 300.f), pathFill, pathBorder, false, true, false});
    map.addRoad({sf::FloatRect( 930.f, 840.f,   65.f, 300.f), pathFill, pathBorder, false, true, false});
    map.addRoad({sf::FloatRect( 500.f, 840.f,   65.f, 300.f), pathFill, pathBorder, false, true, false});
    // Dedicated Entrance Plazas right at building front steps
    map.addRoad({sf::FloatRect(1890.f, 505.f,  300.f,  65.f), plazaFill, pathBorder, false, true, false}); // Mosque entrance plaza
    map.addRoad({sf::FloatRect( 375.f, 560.f,   55.f, 250.f), plazaFill, pathBorder, false, true, false}); // Library front plaza
    map.addRoad({sf::FloatRect(1450.f, 1095.f, 200.f,  45.f), plazaFill, pathBorder, false, true, false}); // EE Dept entrance steps apron
    map.addRoad({sf::FloatRect(1055.f, 1095.f, 180.f,  45.f), plazaFill, pathBorder, false, true, false}); // Physics entrance apron
    map.addRoad({sf::FloatRect( 655.f, 1095.f, 180.f,  45.f), plazaFill, pathBorder, false, true, false}); // CS Dept entrance apron

    // ---- 6 Core Landmarks (exact count preserved for unit test suite) ----
    // 1. Main Gate (east entrance; gate posts on sides block, central boulevard is walkable)
    map.addLandmark({"Main Gate",            sf::FloatRect(2260.f, 655.f, 270.f, 170.f), sf::Color(145, 145, 155), false});
    // 2. Photo Chowk (COMSATS Emblem Roundabout)
    map.addLandmark({"Photo Chowk",          sf::FloatRect(1660.f, 660.f, 190.f, 155.f), sf::Color( 90, 150, 100), true});
    // 3. Mosque (north-east of Photo Chowk)
    map.addLandmark({"Mosque",               sf::FloatRect(1870.f, 365.f, 350.f, 145.f), sf::Color(220, 195, 150), true});
    // 4. EE Department (closest academic block to Photo Chowk & Main Gate axis)
    map.addLandmark({"EE Department",        sf::FloatRect(1405.f, 965.f, 305.f, 135.f), sf::Color(180, 115,  90), true});
    // 5. Big Lawn (central green meadow, walkable)
    map.addLandmark({"Big Lawn",             sf::FloatRect( 545.f, 450.f, 500.f, 250.f), sf::Color( 85, 165,  85), false});
    // 6. Junaid Zaidi Library (west end of Big Lawn)
    map.addLandmark({"Junaid Zaidi Library", sf::FloatRect(  85.f, 525.f, 290.f, 175.f), sf::Color(165,  95,  80), true});

    // ---- Additional Building & Boundary Obstacles (aligned to exact building footprints) ----
    map.addObstacle(sf::FloatRect( 995.f,  975.f, 295.f, 125.f));  // Physics Block
    map.addObstacle(sf::FloatRect( 580.f,  980.f, 325.f, 120.f));  // CS Department (Academic Block 2)
    map.addObstacle(sf::FloatRect(1285.f,  370.f, 275.f,  95.f));  // Student Centre / Old Cafe
    map.addObstacle(sf::FloatRect(1285.f,  115.f, 310.f, 115.f));  // Solar Parking Shed East
    map.addObstacle(sf::FloatRect( 885.f,  115.f, 310.f, 115.f));  // Solar Parking Shed West
    map.addObstacle(sf::FloatRect( 815.f, 1325.f, 225.f, 110.f));  // Faculty Block 2
    map.addObstacle(sf::FloatRect(1135.f, 1325.f, 225.f, 110.f));  // Faculty Block 1
    map.addObstacle(sf::FloatRect(2310.f,  575.f, 250.f,  78.f));  // Main Gate north guardhouse/fence
    map.addObstacle(sf::FloatRect(2310.f,  828.f, 250.f,  78.f));  // Main Gate south shelter/fence
    map.addObstacle(sf::FloatRect(1875.f,  850.f,  46.f,  30.f));  // Campus Map Board base

    // ---- Interactive Building Metadata (for E-key inspection & 3-camera cycling) ----
    map.addBuilding({
        "EE Department",
        "Department of Electrical & Computer Engineering",
        "ee_department",
        "Faces Photo Chowk & Main Gate Boulevard Axis",
        "4-story brick & sandstone academic building featuring a central curtain-glass atrium, flared entrance stairs, curved staircase balconies, and rooftop solar array.",
        sf::FloatRect(1405.f, 965.f, 305.f, 135.f),
        sf::FloatRect(1435.f, 1080.f, 240.f, 95.f),
        {1555.f, 1020.f}
    });
    map.addBuilding({
        "Physics Block",
        "Department of Physics & Applied Sciences",
        "physics_block",
        "Faces South Boulevard & Central Campus Corridor",
        "Curved brick concave atrium facade with green-tinted curtain glazing, 4 aligned laboratory floors, flanking 5-story stairwell tower, and wide stepped portal.",
        sf::FloatRect(995.f, 975.f, 295.f, 125.f),
        sf::FloatRect(1035.f, 1080.f, 220.f, 95.f),
        {1145.f, 1030.f}
    });
    map.addBuilding({
        "CS Department (AB-2)",
        "Department of Computer Science - Academic Block 2",
        "cs_block",
        "Faces South Boulevard & Big Lawn Promenade",
        "Brick-arched ground arcade beneath three cream stucco classroom floors, prominent central brick entrance tower, open corner stair loggias, and rooftop PV panels.",
        sf::FloatRect(580.f, 980.f, 325.f, 120.f),
        sf::FloatRect(630.f, 1080.f, 225.f, 95.f),
        {742.f, 1030.f}
    });
    map.addBuilding({
        "Junaid Zaidi Library",
        "Central University Library & Study Plaza",
        "library",
        "Faces East across Big Lawn Garden Plaza",
        "Iconic sweeping curved brick wings framing a sandstone clock-tower entrance, semicircular steps, ADA accessibility ramp, and rooftop solar plant.",
        sf::FloatRect(85.f, 525.f, 290.f, 175.f),
        sf::FloatRect(210.f, 675.f, 220.f, 125.f),
        {230.f, 610.f}
    });
    map.addBuilding({
        "Campus Mosque",
        "Central Masjid & Ablution Courtyard",
        "mosque",
        "Faces South-West toward Photo Chowk",
        "Three white pointed-arch portico arches, central dome, tall square patterned minaret with crescent finial, and stepped side ablution annex.",
        sf::FloatRect(1870.f, 365.f, 350.f, 145.f),
        sf::FloatRect(1910.f, 495.f, 260.f, 95.f),
        {2045.f, 440.f}
    });
    map.addBuilding({
        "Faculty Block 1",
        "Faculty Offices & Seminar Wing 1",
        "faculty_1",
        "Faces South-West Institutional Plaza",
        "4-story academic tower anchored by a semi-cylindrical glazed brick stairwell core, upper clerestory studio windows, and arched ground portico.",
        sf::FloatRect(1135.f, 1325.f, 225.f, 110.f),
        sf::FloatRect(1145.f, 1235.f, 205.f, 95.f),
        {1248.f, 1375.f}
    });
    map.addBuilding({
        "Faculty Block 2",
        "Faculty Offices & Seminar Wing 2",
        "faculty_2",
        "Faces South-West Institutional Plaza",
        "Symmetric twin faculty wing featuring tall vertical glazed atrium cylinder, brick ventilation tower, and ground-floor arched entrance bays.",
        sf::FloatRect(815.f, 1325.f, 225.f, 110.f),
        sf::FloatRect(825.f, 1235.f, 205.f, 95.f),
        {928.f, 1375.f}
    });
    map.addBuilding({
        "Student Centre (Old Cafe)",
        "Student Common Lounge & Old Cafeteria",
        "student_centre",
        "Faces South toward EE Lawn & Central Walkway",
        "Multi-level student gathering hub situated between Big Lawn and EE Lawn with shaded plaza terraces and rooftop pergola.",
        sf::FloatRect(1285.f, 370.f, 275.f, 95.f),
        sf::FloatRect(1310.f, 455.f, 225.f, 75.f),
        {1420.f, 415.f}
    });
    // ---- Ground-layer lawn & garden decals (strict aspect ratio preserved) ----
    // The three rectangular lawn pictures were replaced by irregular, connected procedural lawns
    // (addLawn calls near the end of this function), so no flat green boxes remain on the map.

    // ---- Depth-sorted buildings & landmarks (exact natural aspect ratios, bottom-centre anchor) ----
    map.addProp({"main_gate",       {}, {2425.f, 760.f}, aspectSize(376.f, 1129.f, 570.f), 650.f,  false, true});
    map.addProp({"logo_roundabout", {}, {1755.f, 830.f}, aspectSize(310.f,  875.f, 698.f), 748.f,  false, false});
    map.addProp({"mosque",          {}, {2045.f, 515.f}, aspectSize(410.f, 1185.f, 664.f), 505.f,  false, true});
    map.addProp({"solar_parking",   {}, {1440.f, 240.f}, aspectSize(340.f, 1070.f, 676.f), 225.f,  false, true});
    map.addProp({"solar_parking",   {}, {1040.f, 240.f}, aspectSize(340.f, 1070.f, 676.f), 225.f,  false, true});
    map.addProp({"student_centre",  {}, {1422.f, 472.f}, aspectSize(275.f, 1185.f, 703.f), 462.f,  false, true});
    map.addProp({"ee_department",   {}, {1558.f, 1108.f},aspectSize(380.f, 1244.f, 673.f), 1098.f, false, true});
    map.addProp({"physics_block",   {}, {1145.f, 1108.f},aspectSize(340.f, 1174.f, 679.f), 1098.f, false, true});
    map.addProp({"cs_block",        {}, { 742.f, 1108.f},aspectSize(365.f, 1268.f, 556.f), 1098.f, false, true});
    map.addProp({"library",         {}, { 230.f, 706.f}, aspectSize(380.f, 1243.f, 684.f), 696.f,  false, true});
    map.addProp({"faculty_2",       {}, { 928.f, 1442.f},aspectSize(250.f,  947.f, 695.f), 1432.f, false, true});
    map.addProp({"faculty_1",       {}, {1248.f, 1442.f},aspectSize(250.f,  947.f, 703.f), 1432.f, false, true});
    map.addProp({"map_board", {0, 0, 248, 661}, {1898.f, 875.f}, aspectSize(44.f, 248.f, 661.f), 875.f, false, false});

    // ---- Boulevard Bus Shelter & Perimeter Props ----
    const sf::IntRect greenShelter(0, 0, 466, 526);
    const sf::IntRect benchRect(711, 232, 232, 183);
    const sf::IntRect lampRect(1047, 456, 134, 214);
    map.addProp({"shelter_fence", greenShelter, {2115.f, 855.f}, aspectSize(95.f, 466.f, 526.f), 855.f, false, false});
    map.addProp({"props_pack", benchRect, {1620.f, 895.f}, aspectSize(52.f, 232.f, 183.f), 895.f, false, false});
    map.addProp({"props_pack", benchRect, { 470.f, 785.f}, aspectSize(52.f, 232.f, 183.f), 785.f, false, false});
    map.addProp({"props_pack", lampRect,  {2030.f, 650.f}, aspectSize(38.f, 134.f, 214.f), 650.f, false, false});
    map.addProp({"props_pack", lampRect,  {2030.f, 835.f}, aspectSize(38.f, 134.f, 214.f), 835.f, false, false});
    map.addProp({"props_pack", lampRect,  {1845.f, 650.f}, aspectSize(38.f, 134.f, 214.f), 650.f, false, false});

    // ---- Decorative NPC Students on Campus Plazas (6 unique remaining sprites, 52 px tall to match quest NPCs) ----
    auto npcSize = [](float natW, float natH) {
        return sf::Vector2f(std::round(52.f * (natW / natH)), 52.f);
    };
    map.addProp({"npc_pair_1", {636, 0, 213, 645}, {1425.f,  595.f}, npcSize(213.f, 645.f),  595.f, false, false});
    map.addProp({"npc_pair_2", {882, 0, 214, 647}, {1945.f,  550.f}, npcSize(214.f, 647.f),  550.f, false, false});
    map.addProp({"npc_pair_3", {704, 0, 220, 655}, { 685.f, 1142.f}, npcSize(220.f, 655.f), 1142.f, false, false});
    map.addProp({"npc_pair_4", {  0, 6, 219, 637}, {1185.f,  735.f}, npcSize(219.f, 637.f),  735.f, false, false});
    map.addProp({"npc_pair_5", {  0, 5, 213, 644}, { 990.f, 1255.f}, npcSize(213.f, 644.f), 1255.f, false, false});
    map.addProp({"npc_pair_5", {785, 0, 228, 650}, {2160.f,  678.f}, npcSize(228.f, 650.f),  678.f, false, false});

    // ---- Decorative trees & bushes with small trunk collision footprints ----
    const sf::IntRect redTree(0, 0, 243, 392);
    const sf::IntRect greenTree(332, 72, 314, 314);
    const sf::IntRect pineTree(736, 109, 137, 282);
    const sf::IntRect bushRect(885, 231, 135, 158);
    const sf::IntRect hedgeRect(238, 573, 545, 96);

    struct TreeSpot { sf::IntRect rect; sf::Vector2f pos; float width; };
    const std::vector<TreeSpot> trees = {
        {greenTree, {2205.f, 585.f}, 110.f},
        {pineTree,  {2085.f, 610.f},  58.f},
        {redTree,   {2205.f, 940.f},  98.f},
        {greenTree, {1995.f, 955.f}, 110.f},
        {pineTree,  {1620.f, 515.f},  58.f},
        {redTree,   { 505.f, 430.f},  94.f},
        {greenTree, { 475.f, 920.f}, 105.f},
        {pineTree,  { 640.f, 945.f},  56.f},
        {redTree,   {1360.f, 935.f},  90.f},
        {greenTree, { 950.f, 940.f}, 100.f},
        {bushRect,  {2260.f, 645.f},  48.f},
        {bushRect,  {2260.f, 845.f},  48.f},
        {bushRect,  {1365.f, 1110.f}, 46.f},
        {bushRect,  {1725.f, 1110.f}, 46.f},
    };
    for (const auto& t : trees) {
        map.addProp({"trees_pack", t.rect, t.pos, aspectSize(t.width, static_cast<float>(t.rect.width), static_cast<float>(t.rect.height)), t.pos.y, false, false});
        map.addObstacle(sf::FloatRect(t.pos.x - 14.f, t.pos.y - 14.f, 28.f, 14.f));
    }

    // Perimeter hedge along the south-west garden walk
    map.addProp({"trees_pack", hedgeRect, {795.f, 898.f}, aspectSize(165.f, 545.f, 96.f), 898.f, false, false});
    map.addObstacle(sf::FloatRect(715.f, 880.f, 160.f, 18.f));

    // ---- Natural irregular lawns (drawn under roads, so they flow into each other around the paths) ----
    const sf::Color grassA(80, 158, 70), grassB(88, 168, 74), grassC(72, 148, 66);
    struct LawnSpec { float x, y, rx, ry; sf::Color c; };
    const std::vector<LawnSpec> lawnSpecs = {
        // Big Lawn complex in front of the library
        { 800.f, 525.f, 330.f, 190.f, grassB}, { 620.f, 640.f, 160.f, 90.f, grassA}, {1010.f, 430.f, 150.f, 90.f, grassA},
        { 960.f, 640.f, 190.f,  70.f, grassC},
        // Between Student Centre and the central path, plus the EE side lawn
        {1415.f, 598.f, 205.f, 110.f, grassB}, {1250.f, 560.f, 90.f, 80.f, grassA},
        // Garden strip north of the south buildings
        { 780.f, 942.f, 300.f,  42.f, grassC}, {1150.f, 940.f, 170.f, 40.f, grassA}, {1520.f, 935.f, 120.f, 36.f, grassC},
        // North side
        {1000.f, 150.f, 430.f,  95.f, grassA}, {1520.f, 165.f, 290.f, 85.f, grassB}, { 240.f, 380.f, 175.f, 110.f, grassB},
        {2050.f, 320.f, 260.f, 110.f, grassA}, {2360.f, 470.f, 190.f, 110.f, grassB}, {1760.f, 190.f, 90.f, 80.f, grassC},
        // West (library) side
        { 190.f, 900.f, 130.f, 190.f, grassA}, { 200.f,1110.f, 140.f,  70.f, grassB}, { 190.f, 250.f, 100.f, 70.f, grassC},
        // South and east
        {2150.f,1010.f, 330.f, 160.f, grassB}, {1940.f,1215.f, 240.f, 140.f, grassA}, {2370.f,1260.f, 220.f, 170.f, grassC},
        {1580.f,1335.f, 250.f,  95.f, grassA}, { 640.f,1430.f, 330.f,  55.f, grassB}, {1930.f, 930.f, 120.f, 60.f, grassC},
        {1100.f,1440.f, 120.f,  45.f, grassC}, {2380.f, 330.f, 150.f, 90.f, grassC},
    };
    unsigned lawnSeed = 7001;
    for (const LawnSpec& sp : lawnSpecs) {
        map.addLawn(makeLawn({sp.x, sp.y}, sp.rx, sp.ry, lawnSeed, sp.c));
        lawnSeed += 17;
    }

    // Path from the Student Centre entrance down to the central walkway (previously a dead end)
    map.addRoad({sf::FloatRect(1395.f, 528.f, 62.f, 174.f), pathFill, pathBorder, false, true, false});

    // ---- Dense, varied tree planting: boundary belts, road-side rows, groves, lawn edges ----
    {
        std::mt19937 rng(20261215u);
        auto rnd = [&](float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); };

        struct Species { const char* key; sf::IntRect rect; float wMin, wMax; };
        const Species red   {"trees_pack", redTree,   78.f, 112.f};
        const Species green {"trees_pack", greenTree, 90.f, 128.f};
        const Species pine  {"trees_pack", pineTree,  44.f,  68.f};
        const Species bush  {"trees_pack", bushRect,  34.f,  54.f};
        const Species oak   {"lush_trees", sf::IntRect(881, 12, 386, 308),  120.f, 175.f};
        const Species autumn{"lush_trees", sf::IntRect(430, 421, 322, 259), 105.f, 150.f};
        const Species pines {"lush_trees", sf::IntRect(12, 355, 312, 322),  110.f, 150.f};
        const std::vector<Species> big   = {green, green, red, oak, oak, autumn, pines};
        const std::vector<Species> small = {pine, pine, bush, green, red};

        struct Placed { sf::Vector2f p; };
        std::vector<sf::Vector2f> placed;
        for (const auto& t : trees) placed.push_back(t.pos);

        // Areas that must stay open.
        std::vector<sf::FloatRect> avoid;
        for (const sf::FloatRect& o : map.getObstacles()) {
            if (o.width * o.height > 2500.f) avoid.emplace_back(o.left - 42.f, o.top - 30.f, o.width + 84.f, o.height + 60.f);
        }
        for (const BuildingInfo& b : map.getBuildings()) {
            avoid.emplace_back(b.entranceZone.left - 30.f, b.entranceZone.top - 40.f,
                               b.entranceZone.width + 60.f, b.entranceZone.height + 70.f);
        }
        for (const Landmark& l : map.getLandmarks()) {   // Main Gate / lawn landmarks that do not block
            if (!l.blocksMovement && l.name == "Main Gate") avoid.emplace_back(l.area.left - 20.f, l.area.top - 20.f, l.area.width + 40.f, l.area.height + 40.f);
        }
        std::vector<std::pair<sf::Vector2f, float>> keepClear;
        for (const sf::Vector2f& pt : RandomSpawnManager::candidatePool()) keepClear.push_back({pt, 62.f});
        for (const sf::Vector2f& n : {sf::Vector2f(1475.f, 1135.f), sf::Vector2f(1570.f, 760.f),
                                       sf::Vector2f(1080.f, 1180.f), sf::Vector2f(425.f, 725.f)}) {
            keepClear.push_back({n, 85.f});
        }
        keepClear.push_back({LevelData::PLAYER_START, 110.f});

        auto blocked = [&](sf::Vector2f p) {
            if (p.x < 22.f || p.x > 2578.f || p.y < 60.f || p.y > 1485.f) return true;
            for (const RoadRect& rd : map.getRoads()) {
                const sf::FloatRect e(rd.area.left - 14.f, rd.area.top - 10.f, rd.area.width + 28.f, rd.area.height + 36.f);
                if (e.contains(p)) return true;
            }
            for (const sf::FloatRect& a : avoid) if (a.contains(p)) return true;
            for (const auto& k : keepClear) {
                const float dx = p.x - k.first.x, dy = p.y - k.first.y;
                if (dx * dx + dy * dy < k.second * k.second) return true;
            }
            return false;
        };
        auto tooClose = [&](sf::Vector2f p, float d) {
            for (const sf::Vector2f& q : placed) {
                const float dx = p.x - q.x, dy = (p.y - q.y) * 1.6f;
                if (dx * dx + dy * dy < d * d) return true;
            }
            return false;
        };
        auto plant = [&](const Species& sp, sf::Vector2f p, float minGap) {
            if (blocked(p) || tooClose(p, minGap)) return false;
            const float w = rnd(sp.wMin, sp.wMax);
            map.addProp({sp.key, sp.rect, p,
                         aspectSize(w, static_cast<float>(sp.rect.width), static_cast<float>(sp.rect.height)),
                         p.y, false, false});
            map.addObstacle(sf::FloatRect(p.x - 14.f, p.y - 14.f, 28.f, 14.f));
            placed.push_back(p);
            return true;
        };
        auto pick = [&](const std::vector<Species>& v) { return v[static_cast<std::size_t>(rnd(0.f, static_cast<float>(v.size()) - 0.001f))]; };

        // 1) Boundary belts: two staggered, jittered rows along every map edge.
        for (float x = 30.f; x < 2580.f; x += rnd(52.f, 84.f)) {
            plant(pick(big), {x + rnd(-10.f, 10.f), rnd(100.f, 150.f)}, 38.f);
            plant(pick(big), {x + rnd(-10.f, 10.f), rnd(1440.f, 1480.f)}, 38.f);
        }
        for (float y = 150.f; y < 1450.f; y += rnd(60.f, 92.f)) {
            plant(pick(big), {rnd(34.f, 70.f), y}, 38.f);
            plant(pick(big), {rnd(2530.f, 2570.f), y}, 38.f);
        }

        // 2) Rows along the edges of the long roads (staggered, with natural gaps).
        for (const RoadRect& rd : map.getRoads()) {
            const bool horizontal = rd.area.width >= rd.area.height;
            const float length = horizontal ? rd.area.width : rd.area.height;
            if (length < 380.f) continue;
            for (float t = 30.f; t < length - 20.f; t += rnd(78.f, 118.f)) {
                if (rnd(0.f, 1.f) < 0.22f) continue;   // gap
                const Species& sp = rd.pedestrianOnly ? pick(small) : pick(big);
                const float off = rnd(26.f, 46.f);
                for (int side = 0; side < 2; ++side) {
                    if (rnd(0.f, 1.f) < 0.35f) continue;
                    sf::Vector2f p;
                    if (horizontal) p = {rd.area.left + t, side ? rd.area.top + rd.area.height + off + 20.f : rd.area.top - off + 6.f};
                    else            p = {side ? rd.area.left + rd.area.width + off : rd.area.left - off, rd.area.top + t};
                    plant(sp, p, 44.f);
                }
            }
        }

        // 3) Groves (tight clusters of mixed sizes) in the open corners and beside the lawns.
        struct Grove { float x, y, r; int n; };
        const std::vector<Grove> groves = {
            {2330.f, 330.f, 140.f, 12}, {2370.f,1240.f, 170.f, 15}, {2150.f,1050.f, 150.f, 12}, {1940.f,1230.f, 130.f, 9},
            { 190.f, 385.f, 130.f, 9},  { 700.f, 165.f, 120.f, 8},  {1860.f, 165.f, 110.f, 8},  {2300.f, 175.f, 120.f, 9},
            { 200.f,1110.f, 100.f, 6},  {1590.f,1335.f, 120.f, 7},  { 640.f,1430.f, 140.f, 8},  {1950.f, 930.f, 100.f, 6},
            {1050.f,  150.f, 110.f, 6}, { 185.f, 905.f, 90.f, 5},   {2060.f, 330.f, 110.f, 6},  {2480.f, 700.f, 60.f, 3},
        };
        for (const Grove& g : groves) {
            int made = 0;
            for (int tries = 0; tries < g.n * 14 && made < g.n; ++tries) {
                const float ang = rnd(0.f, 6.2831853f), rr = g.r * std::sqrt(rnd(0.f, 1.f));
                const sf::Vector2f p{g.x + std::cos(ang) * rr, g.y + std::sin(ang) * rr * 0.75f};
                const Species& sp = (rnd(0.f, 1.f) < 0.55f) ? pick(big) : pick(small);
                if (plant(sp, p, 34.f)) ++made;
            }
        }

        // 4) Loose trees and bushes around the edge of every lawn (some inside, some outside the outline).
        for (const Lawn& lawn : map.getLawns()) {
            for (std::size_t i = 0; i < lawn.outline.size(); i += 3 + static_cast<std::size_t>(rnd(0.f, 2.f))) {
                if (rnd(0.f, 1.f) < 0.3f) continue;
                const sf::Vector2f o = lawn.outline[i];
                const sf::Vector2f dir = {lawn.centre.x - o.x, lawn.centre.y - o.y};
                const float len = std::max(1.f, std::sqrt(dir.x * dir.x + dir.y * dir.y));
                const float inset = rnd(-18.f, 34.f);
                const sf::Vector2f p{o.x + dir.x / len * inset, o.y + dir.y / len * inset};
                plant(rnd(0.f, 1.f) < 0.4f ? pick(small) : pick(big), p, 56.f);
            }
        }
    }

    return map;
}

void CampusMap::drawProp(sf::RenderTarget& target, const MapProp& prop, const AssetManager* assets) {
    // Ground footprint shadow so buildings sit solidly on the terrain instead of looking flat
    if (prop.castShadow && !prop.groundLayer) {
        sf::RectangleShape shadow(sf::Vector2f(prop.displaySize.x * 0.90f, prop.displaySize.y * 0.24f));
        shadow.setOrigin(shadow.getSize().x / 2.f, shadow.getSize().y * 0.65f);
        shadow.setPosition(prop.anchorPos.x + 8.f, prop.anchorPos.y + 6.f);
        shadow.setFillColor(sf::Color(12, 18, 28, 72));
        target.draw(shadow);
    }

    const sf::Texture* tex = assets ? assets->getTexture(prop.textureKey) : nullptr;
    if (!tex) {
        sf::RectangleShape fallback(prop.displaySize);
        fallback.setOrigin(prop.displaySize.x / 2.f, prop.displaySize.y);
        fallback.setPosition(prop.anchorPos);
        fallback.setFillColor(sf::Color(90, 140, 90, 180));
        target.draw(fallback);
        return;
    }

    sf::Sprite sprite(*tex);
    if (prop.textureRect.width > 0 && prop.textureRect.height > 0) {
        sprite.setTextureRect(prop.textureRect);
    }
    const sf::FloatRect local = sprite.getLocalBounds();
    if (local.width > 0.f && local.height > 0.f) {
        sprite.setScale(prop.displaySize.x / local.width, prop.displaySize.y / local.height);
    }
    sprite.setOrigin(local.width / 2.f, local.height);
    sprite.setPosition(prop.anchorPos);
    target.draw(sprite);
}

void CampusMap::buildGrassGeometry() const {
    grassTriangles_.clear();
    grassTufts_.clear();
    std::mt19937 rng(424242u);
    auto rnd = [&](float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng); };
    auto shade = [](sf::Color c, int d, int a = 255) {
        auto cl = [](int v) { return static_cast<sf::Uint8>(std::max(0, std::min(255, v))); };
        return sf::Color(cl(c.r + d), cl(c.g + d), cl(c.b + d), cl(a));
    };
    auto fan = [&](const std::vector<sf::Vector2f>& ring, sf::Vector2f centre, sf::Color col) {
        for (std::size_t i = 0; i < ring.size(); ++i) {
            grassTriangles_.append(sf::Vertex(centre, col));
            grassTriangles_.append(sf::Vertex(ring[i], col));
            grassTriangles_.append(sf::Vertex(ring[(i + 1) % ring.size()], col));
        }
    };
    auto scaled = [](const Lawn& l, float k) {
        std::vector<sf::Vector2f> out;
        for (const sf::Vector2f& p : l.outline) out.emplace_back(l.centre.x + (p.x - l.centre.x) * k, l.centre.y + (p.y - l.centre.y) * k);
        return out;
    };

    // Soft, large colour patches over the base grass so open ground is not one flat colour.
    for (int i = 0; i < 70; ++i) {
        const Lawn patch = makeLawn({rnd(bounds_.left, bounds_.left + bounds_.width), rnd(bounds_.top, bounds_.top + bounds_.height)},
                                    rnd(90.f, 220.f), rnd(60.f, 140.f), 900u + static_cast<unsigned>(i),
                                    sf::Color(0, 0, 0, 0));
        const int d = (i % 2 == 0) ? 9 : -9;
        fan(patch.outline, patch.centre, sf::Color(d > 0 ? 120 : 52, d > 0 ? 180 : 118, d > 0 ? 90 : 50, 34));
    }

    for (const Lawn& lawn : lawns_) {
        fan(scaled(lawn, 1.045f), lawn.centre, shade(lawn.fill, -26));          // darker soft edge
        fan(lawn.outline, lawn.centre, lawn.fill);                              // main grass
        fan(scaled(lawn, 0.72f), lawn.centre, shade(lawn.fill, 12, 150));       // lighter sun-lit middle

        // Tufts of grass blades scattered inside the lawn (star-shaped, so any radius inside is inside).
        double area = 0.0;
        for (std::size_t i = 0; i < lawn.outline.size(); ++i) {
            const sf::Vector2f p = lawn.outline[i], q = lawn.outline[(i + 1) % lawn.outline.size()];
            area += 0.5 * std::abs((p.x - lawn.centre.x) * (q.y - lawn.centre.y) - (q.x - lawn.centre.x) * (p.y - lawn.centre.y));
        }
        const int tufts = static_cast<int>(area / 650.0);
        for (int t = 0; t < tufts; ++t) {
            const std::size_t i = static_cast<std::size_t>(rnd(0.f, static_cast<float>(lawn.outline.size()) - 0.001f));
            const sf::Vector2f o = lawn.outline[i];
            const float k = std::sqrt(rnd(0.f, 0.93f));
            const sf::Vector2f pos{lawn.centre.x + (o.x - lawn.centre.x) * k, lawn.centre.y + (o.y - lawn.centre.y) * k};
            const sf::Color blade = shade(lawn.fill, rnd(0.f, 1.f) < 0.5f ? -22 : 20, 150);
            const float h = rnd(3.f, 6.f);
            grassTufts_.append(sf::Vertex({pos.x, pos.y}, blade));
            grassTufts_.append(sf::Vertex({pos.x + rnd(-2.f, 2.f), pos.y - h}, blade));
            grassTufts_.append(sf::Vertex({pos.x + 3.f, pos.y}, blade));
            grassTufts_.append(sf::Vertex({pos.x + 3.f + rnd(-1.f, 3.f), pos.y - h * 0.8f}, blade));
        }
    }
    grassBuilt_ = true;
}

void CampusMap::drawGround(sf::RenderTarget& target, const AssetManager* assets) const {
    // Muted base grass (open ground between lawns, roads and trees)
    sf::RectangleShape ground(sf::Vector2f(bounds_.width, bounds_.height));
    ground.setPosition(bounds_.left, bounds_.top);
    ground.setFillColor(sf::Color(92, 150, 78));
    target.draw(ground);

    if (!grassBuilt_) buildGrassGeometry();
    target.draw(grassTriangles_);
    target.draw(grassTufts_);

    // Asphalt roads, raised curbs, sidewalks, plazas, and pedestrian paths.
    for (const RoadRect& rd : roads_) {
        drawPavedRoad(target, rd);
    }

    // Central palm-tree boulevard median between Main Gate and Photo Chowk (visual divider)
    sf::RectangleShape median(sf::Vector2f(235.f, 18.f));
    median.setPosition(1940.f, 730.f);
    median.setFillColor(sf::Color(76, 148, 68));
    median.setOutlineColor(sf::Color(44, 48, 56));
    median.setOutlineThickness(2.f);
    target.draw(median);

    // Pedestrian crosswalk at the Main Boulevard approach to Photo Chowk.
    // Stripes run across the carriageway instead of floating as small tiles.
    for (int i = 0; i < 6; ++i) {
        sf::RectangleShape stripe(sf::Vector2f(12.f, 92.f));
        stripe.setPosition(1810.f + static_cast<float>(i) * 18.f, 690.f);
        stripe.setFillColor(sf::Color(242, 236, 224, 190));
        target.draw(stripe);
    }

    // Zebra crossing over the new west-campus T-junction.
    for (int i = 0; i < 5; ++i) {
        sf::RectangleShape stripe(sf::Vector2f(58.f, 6.f));
        stripe.setPosition(746.f, 1243.f + static_cast<float>(i) * 10.f);
        stripe.setFillColor(sf::Color(242, 244, 239, 205));
        target.draw(stripe);
    }

    // Ground-layer lawn artwork
    for (const MapProp& prop : props_) {
        if (prop.groundLayer) {
            drawProp(target, prop, assets);
        }
    }
}

void CampusMap::drawLandmarkLabels(sf::RenderTarget& target, const sf::Font& font,
                                   const BuildingInfo* highlighted) const {
    // Subtle glowing entrance marker for every interactive building
    for (const BuildingInfo& b : buildings_) {
        const bool active = (highlighted == &b);
        sf::RectangleShape zone(sf::Vector2f(b.entranceZone.width * 0.45f, 8.f));
        zone.setOrigin(zone.getSize().x / 2.f, 4.f);
        zone.setPosition(b.entranceZone.left + b.entranceZone.width / 2.f,
                         b.entranceZone.top + 14.f);
        zone.setFillColor(active ? sf::Color(240, 191, 72, 220) : sf::Color(240, 191, 72, 85));
        target.draw(zone);
    }

    // Draw clean nameplates for all buildings (and non-blocking landmarks like Big Lawn / Main Gate)
    auto drawBadge = [&](const std::string& name, float lx, float ly, bool isHighlighted) {
        sf::Text label(name, font, 14);
        label.setFillColor(isHighlighted ? sf::Color(18, 24, 38) : sf::Color::White);
        if (!isHighlighted) {
            label.setOutlineColor(sf::Color(18, 24, 38));
            label.setOutlineThickness(1.5f);
        }
        const sf::FloatRect tb = label.getLocalBounds();
        label.setOrigin(tb.left + tb.width / 2.f, tb.top + tb.height / 2.f);

        sf::RectangleShape pill(sf::Vector2f(tb.width + 18.f, tb.height + 10.f));
        pill.setOrigin(pill.getSize().x / 2.f, pill.getSize().y / 2.f);
        pill.setPosition(lx, ly);
        pill.setFillColor(isHighlighted ? sf::Color(240, 191, 72, 235) : sf::Color(15, 22, 38, 190));
        pill.setOutlineColor(isHighlighted ? sf::Color(255, 244, 195) : sf::Color(240, 191, 72, 165));
        pill.setOutlineThickness(isHighlighted ? 2.f : 1.f);

        label.setPosition(lx, ly);
        target.draw(pill);
        target.draw(label);
    };

    for (const Landmark& lm : landmarks_) {
        if (lm.name == "Main Gate" || lm.name == "Photo Chowk" || lm.name == "Big Lawn") {
            const float lx = lm.area.left + lm.area.width / 2.f;
            const float ly = lm.blocksMovement ? (lm.area.top - 22.f) : (lm.area.top + lm.area.height / 2.f);
            drawBadge(lm.name, lx, ly, false);
        }
    }

    for (const BuildingInfo& b : buildings_) {
        const float lx = b.footprint.left + b.footprint.width / 2.f;
        const float ly = b.footprint.top - 24.f;
        drawBadge(b.name, lx, ly, highlighted == &b);
    }
}

void CampusMap::draw(sf::RenderTarget& target, const sf::Font& font, const AssetManager* assets) const {
    drawGround(target, assets);
    for (const MapProp& prop : props_) {
        if (!prop.groundLayer) {
            drawProp(target, prop, assets);
        }
    }
    drawLandmarkLabels(target, font);
}

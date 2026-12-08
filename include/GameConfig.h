// GameConfig.h
// Shared display and gameplay constants. The world is drawn through a camera view that is
// VIEW_ZOOM times smaller than the window, so one art pixel becomes VIEW_ZOOM screen pixels
// (crisp pixel-art look). All world coordinates, speeds and hitboxes are in art pixels.
#pragma once

namespace GameConfig {
    constexpr unsigned WINDOW_WIDTH  = 1024;
    constexpr unsigned WINDOW_HEIGHT = 768;

    constexpr unsigned VIEW_ZOOM   = 2;                                          // integer zoom only
    constexpr float HUD_HEIGHT = 48.f;   // screen pixels: the HUD bar; the world is drawn BELOW it
                                         // so the player is never hidden at the top edge of the world

    // The world viewport is the window minus the HUD bar: 1024 x 720 screen px -> 512 x 360 art px.
    constexpr float    VIEW_WIDTH  = static_cast<float>(WINDOW_WIDTH / VIEW_ZOOM);                    // 512
    constexpr float    VIEW_HEIGHT = (static_cast<float>(WINDOW_HEIGHT) - HUD_HEIGHT) / VIEW_ZOOM;    // 360

    constexpr float PLAYER_SPEED  = 110.f;   // world pixels per second
    constexpr float PLAYER_HITBOX_W = 12.f;  // feet-level collision box, world pixels
    constexpr float PLAYER_HITBOX_H = 8.f;
    constexpr float CAMERA_SMOOTHING = 8.f;  // higher = camera catches up faster
}

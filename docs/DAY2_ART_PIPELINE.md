# Day 2 — real COMSATS campus artwork pipeline

Status: **planning only.** No artwork has been generated or integrated yet.

## Goal
Replace the placeholder rectangles with approved hand-made pixel art of the COMSATS campus,
without changing the existing Day 1 architecture (Game / Player / CampusMap / Camera / AssetManager
/ Area / Door / Collectible classes stay in place).

## Where art goes
```
assets/
  fonts/          font.ttf + FONT_LICENSE.txt (already present)
  tiles/          ground, paths, grass, water tiles
  sprites/        buildings, trees, props, player
  maps/           optional Tiled or JSON map data
references/       real satellite/building photos (NOT committed; ignored by .gitignore)
```
Every committed file must be added to the register in `docs/ASSET_LICENSES.md`.

## Working rules
1. Keep the `createDefaultCampus()` layout API; art is drawn on top of the same collision rectangles.
2. Landmark rectangles in `CampusMap` remain the source of truth for collision.
3. Use `AssetManager::texture("sprites/...")` so assets are found relative to the executable.
4. Pixel art: nearest-neighbour filtering is already set in `AssetManager::texture`.
5. Do not commit official COMSATS logos or unlicensed photos.

## Suggested Day 2 steps
1. Collect reference photos into `references/` (local only).
2. Draw ONE sample building, have the team approve proportions and palette.
3. Add the approved image under `assets/sprites/` and record it in `ASSET_LICENSES.md`.
4. Integrate that one building behind the existing "Admin Block" landmark and test.
5. Only after approval, repeat for the remaining buildings and ground tiles.

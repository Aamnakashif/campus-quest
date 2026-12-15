# Campus Quest - A COMSATS Scavenger Hunt
CSC241 OOP semester project (BEE-3A, Fall 2026). C++17 + SFML 2.6.2.

Walk around a 2.5D COMSATS Islamabad campus with **WASD / arrow keys** for a one-minute scavenger hunt. Meet four students to unlock their quests, find four randomized time bonuses, and complete all 8 objectives.
Bonus items add 15 seconds. NPC conversations start automatically when approached. **P** pauses, **Esc** quits/menu. The menu, pause and results screens can also be clicked with the mouse. Your best score is saved in `best_score.txt`.

The interface runs at **1280 x 720** with a campus-map menu backdrop, a framed hero card, a modern HUD (score / timer bar / item progress), a framed minimap, and card-style pause and results screens.

## Build
See `docs/SETUP_GUIDE.md`. Short version (Windows, g++ 13.1.0 + SFML 2.6.2 in `C:\SFML-2.6.2`): run `build.bat`.

## Structure
| File | Class | OOP idea |
|---|---|---|
| IGameContext.h | IGameContext | interface / abstraction |
| AssetManager | AssetManager | encapsulation, RAII texture cache |
| Camera | Camera | encapsulation, bounded viewport follow |
| Collectible | Collectible (abstract) | abstraction, encapsulation, template method |
| PointItem, TimeBonus, QuestItem | derived classes | inheritance, polymorphism |
| QuestManager, NPC | quest state + automatic character interaction | encapsulation, composition |
| RandomSpawnManager | walkable randomized spawn selection | abstraction, collision-aware data |
| ScoreManager | ScoreManager, ScoreFileException | file handling, exceptions |
| Player | Player, Facing | encapsulation, sprite animation, feet hitbox |
| CampusMap | CampusMap, Landmark, MapProp, RoadRect | composition, collision data, depth sorting |
| Game | Game | composition, game loop, state machine |
| LevelData | level constants + item factory | data-driven design |
Tests: `tests/test_logic.cpp` (147 checks, no window needed).

## Credits
Font: DejaVu Sans (free licence, see assets/fonts/FONT_LICENSE.txt). Team: Aamna Kashif (FA25-BEE-011), Aliza Almas (FA25-BEE-046).

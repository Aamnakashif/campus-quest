# What to draw in draw.io (https://app.diagrams.net/)
Use the "UML" shape library. Italic name = abstract. `-` private, `#` protected, `+` public.

## Classes
**«interface» IGameContext**: `+addScore(points: int)`, `+addTime(seconds: float)`, `+showMessage(text: string)` (all abstract)

**AssetManager**: `-textures: unordered_map<string, Texture>`, `-lastError: string`;
`+loadTexture(key, relativePath, smooth)`, `+hasTexture(key)`, `+getTexture(key): const Texture*`, `+loadCampusAssets(): int`, `+getLastError()`

**Camera**: `-view: View`, `-worldBounds: FloatRect`, `-lerpSpeed: float`;
`+Camera(viewSize, worldBounds, lerpSpeed)`, `+centerOn(target)`, `+follow(target, dt)`, `+setWorldBounds(bounds)`, `+setViewSize(viewSize)`, `+setViewport(viewport)`, `+getView()`, `+getCenter()`, `+getViewSize()`, `-clampCenter(desired): Vector2f`

**Collectible (abstract)**
- `-name: string`, `-position: Vector2f`, `-radius: float`, `-collected: bool`, `-textureKey: string`, `-textureRect: IntRect`, `-animTime: float`
- `+Collectible(name, position, radius)`, `+~Collectible()` (virtual)
- `+setSprite(textureKey, textureRect)`, `+update(dt)`
- `+collect(context: IGameContext&): bool`
- `+draw(target: RenderTarget&, assets: const AssetManager*) const` (virtual)
- `+isRequired(): bool` (abstract)
- `+getName()`, `+getPosition()`, `+getRadius()`, `+isCollected()`, `+getBounds(): FloatRect`
- `#applyEffect(context: IGameContext&)` (abstract), `#getColor(): Color` (abstract)

**PointItem**: `-points: int`; `+PointItem(name, position, points)`, `+isRequired(): bool`, `+getPoints(): int`, `#applyEffect(...)`, `#getColor()`

**TimeBonus**: `-seconds: float`; `+TimeBonus(name, position, seconds)`, `+isRequired(): bool`, `+getSeconds(): float`, `+draw(...)`, `#applyEffect(...)`, `#getColor()`

**ScoreFileException** (extends std::runtime_error): `+ScoreFileException(message: string)`

**ScoreManager**: `-filePath: string`, `-score: int`, `-bestScore: int`, `-newBest: bool`, `-lastError: string`;
`+ScoreManager(filePath)`, `+resetScore()`, `+addPoints(points: int)`, `+loadBestScore()`, `+saveBestIfNeeded(): bool`, `+getScore()`, `+getBestScore()`, `+isNewBest()`, `+getLastError()`, `-readBestFromFile(): int`, `-writeBestToFile()`

**«enumeration» Player::Facing**: Down, Up, Left, Right

**Player**: `-position: Vector2f`, `-speed: float`, `-size: float`, `-facing: Facing`, `-moving: bool`, `-animTimer: float`;
`+Player(startPosition, speed, size)`, `+move(direction, dt, map: CampusMap&)`, `+reset(position)`, `+draw(target, assets)`, `+getPosition()`, `+getBounds()`, `+getSpeed()`, `+setSpeed(speed)`, `+getFacing()`, `+isMoving()`, `-boundsAt(feetCentre): FloatRect`

**Landmark (struct)**: `+name: string`, `+area: FloatRect`, `+color: Color`, `+blocksMovement: bool`
**MapProp (struct)**: `+textureKey: string`, `+textureRect: IntRect`, `+anchorPos: Vector2f`, `+displaySize: Vector2f`, `+sortY: float`, `+groundLayer: bool`
**RoadRect (struct)**: `+area: FloatRect`, `+fill: Color`, `+border: Color`

**CampusMap**: `-bounds: FloatRect`, `-obstacles: RectList`, `-landmarks: vector<Landmark>`, `-props: vector<MapProp>`, `-roads: vector<RoadRect>`;
`+CampusMap(bounds)`, `+createDefaultCampus(): CampusMap` (static), `+addObstacle(rect)`, `+addLandmark(landmark)`, `+addProp(prop)`, `+addRoad(road)`, `+isWalkable(area): bool`, `+getBounds()`, `+getObstacles()`, `+getLandmarks()`, `+getProps()`, `+drawGround(target, assets)`, `+drawProp(target, prop, assets)` (static), `+drawLandmarkLabels(target, font)`, `+draw(target, font, assets)`

**«enumeration» GameState**: Menu, Playing, Paused, Results

**Game** (implements IGameContext): 
`-window: RenderWindow`, `-font: Font`, `-state: GameState`, `-assets: AssetManager`, `-map: CampusMap`, `-camera: Camera`, `-player: Player`, `-scoreManager: ScoreManager`, `-collectibles: vector<unique_ptr<Collectible>>`, `-timeRemaining: float`, `-requiredFound: int`, `-requiredTotal: int`, `-message: string`, `-messageTimer: float`, `-endReason: string`;
`+Game()`, `+run()`, `+addScore(int)`, `+addTime(float)`, `+showMessage(string)`, `+getState()`, `+getTimeRemaining()`, and private: `processEvents()`, `update(dt)`, `render()`, `startRound()`, `endRound(reason)`, `updatePlaying(dt)`, `readDirection()`, `renderMenu()`, `renderWorld()`, `renderHud()`, `renderMinimap()`, `renderPaused()`, `renderResults()`, `drawCenteredText(...)`

(Optional) **LevelData** namespace: `ROUND_SECONDS`, `PLAYER_START`, `makeDefaultCollectibles()`

## Arrows
| From | Arrow type | To | Multiplicity |
|---|---|---|---|
| PointItem | Inheritance (hollow triangle, solid line) | Collectible | |
| TimeBonus | Inheritance | Collectible | |
| Game | Realization (hollow triangle, DASHED line) | IGameContext | |
| ScoreFileException | Inheritance | std::runtime_error | |
| Game | Composition (filled diamond at Game) | AssetManager | 1 |
| Game | Composition | Camera | 1 |
| Game | Composition | Player | 1 |
| Game | Composition | CampusMap | 1 |
| Game | Composition | ScoreManager | 1 |
| Game | Composition | Collectible | 0..* |
| CampusMap | Composition | Landmark | 0..* |
| CampusMap | Composition | MapProp | 0..* |
| CampusMap | Composition | RoadRect | 0..* |
| Collectible | Dependency (dashed open arrow) | IGameContext | |
| Player | Dependency | CampusMap | |
| Player | Dependency | AssetManager | |
| CampusMap | Dependency | AssetManager | |
| Collectible | Dependency | AssetManager | |
| ScoreManager | Dependency | ScoreFileException | |
| Game | Dependency | GameState | |
Export as PNG (File > Export as > PNG, zoom 200%) and insert in the report at Figure 1. Also save the .drawio file in `docs/`.

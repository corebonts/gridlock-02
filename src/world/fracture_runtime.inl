// Included inside DestructionMgr. Geometry is worker-owned until the main
// thread swaps the whole tile and releases its pieces together.
std::vector<Fracture::Structure> structures;
std::vector<Fracture::Piece> pieces;
std::vector<int> dirtyTiles;
std::vector<int> ownedTiles;  // where the damage is the player's doing
bool owned(int tile) const { return std::find(ownedTiles.begin(), ownedTiles.end(), tile) != ownedTiles.end(); }
void own(int tile, int by) {
  if (by != DR_NONE && !owned(tile)) ownedTiles.push_back(tile);
}
int serial = 0;
void dirty(int tile) {
  if (std::find(dirtyTiles.begin(), dirtyTiles.end(), tile) == dirtyTiles.end()) dirtyTiles.push_back(tile);
}
void publish();
Fracture::Structure *findStructure(int tile, int key);
void bridgeStrike(Tile &t, vec3 p, float power);
void strike(vec3 p, vec3 out, float power, int direct = -1, int by = DR_PLAYER);
void stress();
static constexpr int MAX_PIECES = 384;
int bodyLimit() const { return R.lite ? RUBBLE_LITE_N : RUBBLE_N; }
bool spawnPiece(const FractureCut &c, int tile, Mesh &m, bool synthetic, float density, bool falling = false);
void release(const FractureCut &c, int tile, Mesh &skin);
// Keep the full clipped surface even when the rigid-body pool is busy.
// Split overflow along its longest axis into spatially local falling groups.
// Each group costs one draw and one swept ground query, no pair solver.
struct Panel {
  const FractureCut *cut;
  Mesh *mesh;
  vec3 center;
};
void dropGroups(int tile, Panel *panels, int count, int groups);
void pollRebuilds();
static bool clearRoute(vec3 p);
void stepPieces(float dt);
void drawPieces(bool replay, float time);

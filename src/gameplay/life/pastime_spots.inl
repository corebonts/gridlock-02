// Fixed places for pastimes. yaw in radians as yawDir(): forward = (cos yaw, sin yaw) on (x, z), so 0 = east (+x), PI/2 = south (+z).
struct PastimeSpot { float x, z, yaw; };
// Anglers Landing, along the north rail (the rail over the water), 0.52 m inside it. Deck top y = 0.14.
// The river is under most of the deck: terrainY there is the riverbed, so look for the deck from above y = 0.
static constexpr PastimeSpot ANGLER_SPOTS[] = {
    {1076.90f, -2282.24f, -1.570796f},
    {1079.00f, -2282.24f, -1.570796f},
    {1081.05f, -2282.24f, -1.570796f},
    {1083.40f, -2282.24f, -1.570796f},
};
// Last Move, the west and east tables. The middle table is left out: the bronze memorial figure sits on its north seat.
static constexpr PastimeSpot CHESS_SEATS[] = {
    {481.0f, -1040.0f, 1.570796f}, {481.0f, -1038.0f, -1.570796f},
    {487.0f, -1040.0f, 1.570796f}, {487.0f, -1038.0f, -1.570796f},
};
// Flat open ground, 4.5 m or more clear all round. Each group faces the drive or path its passers-by are on.
static constexpr PastimeSpot TAICHI_LAWNS[] = {
    {591.0f, -934.5f, -1.05f},       // Central Park, the south edge by Sixth Avenue
    {476.0f, -934.0f, -1.570796f},   // Central Park, the south edge by Seventh Avenue
    {609.0f, -982.0f, 2.92f},        // Central Park, by the pond, 7.5 m back from the water
    {372.0f, -1171.0f, -1.44f},      // Central Park, west side
    {701.0f, -1298.0f, -0.12f},      // Central Park, north-east
    {671.0f, 435.0f, 0.0f},          // Bryant Park lawn (ground y = 0.51), facing the library end
};

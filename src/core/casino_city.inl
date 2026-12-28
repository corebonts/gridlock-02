// North of North Bluff Road. Every coordinate here is a road centreline.
// Use the same kerbs for the walk graph, zoning, streamed lots and minimap.
namespace CasinoCity {
constexpr float X[] = {-2460, -2310, -2110, -1925, -1740, -1560, -1420};
constexpr float Z[] = {-2025, -1890, -1755, -1620, -1485};
constexpr int NX = std::size(X) - 1, NZ = std::size(Z) - 1;
constexpr const char *avenues[] = {"WEST PARK DR", "RESERVOIR RD", "STARLIGHT AV", "IMPERIAL WAY", "BERGENLINE AV", "PALISADE AV", "BOULEVARD EAST"};
constexpr const char *streets[] = {"NORTH PARK RD", "CASINO BLVD", "SHOWPLACE ST", "ARCADE ST", "GARDEN RD"};
constexpr float airportZ = -1270;
enum Use { MotorInn, Shops, Garage, Hotel, Garden, Theatre, Imperial, Cavalier, Mariner, Clock, Arcade, Gateway };
constexpr Use plan[NZ][NX] = {{MotorInn, Theatre, Garage, Cavalier, Mariner, Garden},
                              {Shops, Hotel, Imperial, Clock, Arcade, Gateway},
                              {Garage, Shops, Hotel, Garden, Garage, Hotel},
                              {Garden, MotorInn, Shops, Garage, Hotel, Shops}};
struct Lot {
  float x0, x1, z0, z1;
  Use use;
  float cx() const { return (x0 + x1) * .5f; }
  float cz() const { return (z0 + z1) * .5f; }
};
inline Lot lot(int i, int j) {
  return {X[i] + NJ_HW, X[i + 1] - NJ_HW, Z[j] + NJ_HW, Z[j + 1] - NJ_HW, plan[j][i]};
}
inline bool contains(vec3 p) {
  return p.x >= X[0] - 25 && p.x <= NjLand::CX0 && p.z >= Z[0] - 25 && p.z <= Z[NZ] + 25;
}
inline bool signal(int i, int j) {
  return j == 1 && i > 0 && i < NX;
}
}  // namespace CasinoCity

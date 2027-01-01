// How each station looks. One row for each metro::Look; the parts themselves are in kit_metro.cpp and the same for all.
// A new look is a new name at the end of metro::Look and a row at the end here. Two stations never need the same row: change a colour, a column or the order
// of things along the walls. What is worth a walk of its own goes into `hall`.
enum MetroColumn { MC_STEEL, MC_IRON, MC_TILED, MC_ROUND };            // riveted H, cast iron with a capital, square pier in tiles, round pier in mosaic
enum MetroRoof { MR_BEAMS, MR_JACK, MR_VAULT, MR_COFFER };             // steel beams, small arches between them, barrel vault over the hall, plaster coffers
enum MetroLamp { ML_TUBE, ML_GLOBE, ML_BULB, ML_TROUGH };              // bare tubes, opal globes, caged bulbs, a lit trough along the edge
enum MetroFence { MF_BARS, MF_MESH, MF_HALF };                         // between the free and the paid part of a hall: iron bars, steel mesh, half a wall with a rail
enum MetroFrieze { MZ_KEY, MZ_CHECK, MZ_WAVE, MZ_DIAMOND, MZ_STRIPE, MZ_BULBS };
enum MetroMotif { MO_LEAF, MO_HARP, MO_SHIP, MO_MASK, MO_STAR, MO_HORSE, MO_BRICK, MO_FERRY, MO_GEAR, MO_ZODIAC, MO_BRIDGE, MO_TULIP };
struct MetroStyle {
  struct Skin {
    unsigned col;
    TileLay lay;
  };
  Skin wall, dado, floor;
  unsigned trim, steel, ground, ink;  // the border of everything; columns and railings; ground and letters of the mosaics
  float dadoH, wear;                  // wear: 0 as opened, 1 never cleaned
  MetroColumn column;
  MetroRoof roof;
  MetroLamp lamp;
  vec3 light;
  MetroFrieze frieze;
  MetroMotif motif;
  MetroFence fence;
  // What comes one after the other along the walls, a letter for each bay of 4.5 m, over and over. T name in mosaic, A large advert, S two posters of shows,
  // P three small posters, B bench, M map of the network, Z diagram of the line, J drinks and sweets from a machine, Y fare cards from a machine, E fire hose, X advert of the forties, K stairs that were bricked up, L boards and rubble, O motif in a round frame, C telephone, D door that is always locked, G graffiti, _ nothing
  const char *plat, *side;
  // What stands in the paid part of the hall, from one end to the other, evenly spread. R ring of columns under a dome, N newsstand, K poster column,
  // I stand with the maps, B bench all round, F flower stall, H shoeshine stand, V photo booth, _ nothing
  const char *hall;
};
inline const MetroStyle &metroStyle(metro::Look look) {
  static const vec3 COOL{.92f, 1.f, .94f}, WARM{1.f, .80f, .54f}, SOFT{1.f, .91f, .74f};
  static const MetroStyle v[] = {
      // LK_MOSAIC: the first of all, leaves and ochre
      {{0xe9e4d4, TL_BOND}, {0x7a5a34, TL_SQUARE}, {0x8d877a, TL_MOSAIC}, 0xb98a3a, 0x3c5a44, 0x24513c, 0xf2e6c0, .9f, .45f, MC_IRON, MR_JACK, ML_GLOBE, SOFT, MZ_KEY, MO_LEAF, MF_BARS, "TZAB_TPCMJ", "AOYMCE", "_B_I_B_"},
      // LK_ARTS
      {{0xe6ddd0, TL_BOND}, {0x3b4a78, TL_BOND}, {0x8a8a8c, TL_TERRAZZO}, 0xc9a24a, 0x2e3a66, 0x27356a, 0xf4e4b0, 1.05f, .25f, MC_ROUND, MR_COFFER, ML_TROUGH, SOFT, MZ_WAVE, MO_HARP, MF_HALF, "TZSBOSMJ", "OSYOMCE", "_KIB_"},
      // LK_CIRCLE: a grand hall under a vault, sea blue and green with caravels
      {{0xece8dc, TL_BOND}, {0x2f6f6c, TL_SQUARE}, {0xa79f90, TL_TERRAZZO}, 0xc8a040, 0x27585a, 0x1d4f74, 0xf6ecd0, 1.15f, .25f, MC_ROUND, MR_VAULT, ML_GLOBE, SOFT, MZ_KEY, MO_SHIP, MF_BARS, "TBZAOTJMBTAC", "AYOCMAEJ", "NBRIF"},
      // LK_THEATER: oxblood and cream under low arches, lit like a back stage, nothing but shows on the walls
      {{0xd9cfb6, TL_BOND}, {0x6a1f22, TL_BOND}, {0x6d675d, TL_QUARRY}, 0xd2a13c, 0x7a2a26, 0x5e171b, 0xf3cf6a, 1.45f, .85f, MC_STEEL, MR_JACK, ML_BULB, WARM, MZ_BULBS, MO_MASK, MF_MESH, "TZSBGSJDTSCM", "SYSMSGCE", "KHIVK"},
      // LK_TIMES
      {{0xf0eee6, TL_PANEL}, {0x2b2b2e, TL_PANEL}, {0x77757a, TL_TERRAZZO}, 0xd8352a, 0x2a2c30, 0x15171c, 0xffffff, .9f, .5f, MC_TILED, MR_BEAMS, ML_TUBE, COOL, MZ_CHECK, MO_STAR, MF_BARS, "TZASCJABM", "AYMCAJE", "NKBRIKHV"},
      // LK_HERALD
      {{0xe4dfd0, TL_BOND}, {0x3f5a34, TL_SQUARE}, {0x928a7c, TL_TERRAZZO}, 0x9c7a34, 0x39502f, 0x2c4a2a, 0xf0e2b4, 1.1f, .5f, MC_TILED, MR_BEAMS, ML_TUBE, COOL, MZ_STRIPE, MO_HORSE, MF_HALF, "TZB_ACTJM", "AYMCJAE", "NFIBN"},
      // LK_GHOST
      {{0xcfc4a4, TL_BOND}, {0x54442e, TL_BOND}, {0x5b554a, TL_MOSAIC}, 0x6e5a30, 0x4a3a2c, 0x3a3328, 0xd8c99a, 1.2f, 1.f, MC_IRON, MR_JACK, ML_BULB, WARM, MZ_DIAMOND, MO_LEAF, MF_BARS, "TXGKXLTGXB", "G_", "_"},
      // LK_BRICK
      {{0xb0623c, TL_BOND}, {0x4a2c22, TL_BOND}, {0x7c766c, TL_QUARRY}, 0x2c2c2c, 0x2e3236, 0x3a201a, 0xf0dcc0, .8f, .4f, MC_IRON, MR_JACK, ML_BULB, WARM, MZ_STRIPE, MO_BRICK, MF_BARS, "TZPB_GCJM", "PYMGEC", "_BI"},
      // LK_FERRY
      {{0xe8ece8, TL_SQUARE}, {0x274a66, TL_SQUARE}, {0x8f9490, TL_TERRAZZO}, 0xe0842a, 0x24445c, 0x1e4a68, 0xfff0d8, 1.f, .35f, MC_STEEL, MR_VAULT, ML_TROUGH, SOFT, MZ_WAVE, MO_FERRY, MF_HALF, "TZB_AOJCM", "OYMAEC", "_BI_"},
      // LK_CONCRETE
      {{0x9c9a94, TL_PANEL}, {0x6c6a66, TL_PANEL}, {0x706e6a, TL_TERRAZZO}, 0xe08a20, 0xd08420, 0x33363a, 0xffc04a, .7f, .2f, MC_TILED, MR_COFFER, ML_TROUGH, COOL, MZ_STRIPE, MO_GEAR, MF_MESH, "TZ_BMAJC", "AYMCE", "BIB"},
      // LK_VAULT
      {{0xd8c49c, TL_BOND}, {0x5a3c28, TL_PANEL}, {0xa08c70, TL_TERRAZZO}, 0xc79a3c, 0x5c4426, 0x1e3a44, 0xf6dc96, 1.2f, .2f, MC_ROUND, MR_VAULT, ML_GLOBE, WARM, MZ_DIAMOND, MO_ZODIAC, MF_BARS, "TZBAOJMCB", "OYAMCE", "BRNIR"},
      // LK_QUIET
      {{0xdfe2dc, TL_SQUARE}, {0x5a5f78, TL_SQUARE}, {0x807e80, TL_MOSAIC}, 0x8c90a8, 0x484c66, 0x3b4060, 0xe8eaf4, .9f, .55f, MC_STEEL, MR_BEAMS, ML_TUBE, COOL, MZ_DIAMOND, MO_BRIDGE, MF_MESH, "TZB_PMJC_", "MY_CE", "_BI_"},
      // LK_CREAM: the family of the Lexington line
      {{0xefe6c8, TL_BOND}, {0x2c5a8c, TL_BOND}, {0x888278, TL_QUARRY}, 0x2c5a8c, 0x2c4c74, 0x234a78, 0xf6efd8, 1.f, .5f, MC_STEEL, MR_BEAMS, ML_TUBE, COOL, MZ_CHECK, MO_TULIP, MF_BARS, "TZBPTCMJ", "AYMCEP", "_NI_"},
  };
  static_assert(sizeof v / sizeof *v == metro::LK_CREAM + 1, "a row for each metro::Look");
  return v[look];
}

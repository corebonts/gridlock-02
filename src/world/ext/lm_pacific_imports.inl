// The 31st Street produce depot supplies the restaurants over on Madison.
// Trucks can cut through the bonded shed from one cross street to the other.
inline static vec4 lm_pacific_plate;
void lm_pacific_imports_paint() {
  lm_pacific_plate = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x1e424c);
    p.frame(0xc58b3a, 4, 3);
    p.text("PACIFIC IMPORTS", F_IMPACT, 53, 256, 57, 0xf0e3c2, 482);
    p.text("RICE   *   TEA   *   WHOLESALE PRODUCE", F_COND, 18, 256, 19, 0xffc867, 470);
  });
}
void lm_pacific_imports_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extBox({pad.x0, CURB, pad.z0}, {pad.x1, y, pad.z1}, S(0x655f59, M_ASPHALT, .91f), SF_CONCRETE, nr);
  indDriveThruWarehouse({x + 4, y, z}, 43, 42, 9.4f, false, 0x7d9089, nr, &lm_pacific_plate);
  indStacks({x + 33, y, z - 22}, 3, 5, 3, 31, nr);
  indStacks({x + 33, y, z + 15}, 3, 3, 2, 17, nr);
  indHighMastLight({x + 68, y, z - 4}, 16, nr);
  // A brick loft with a raised receiving platform and canvas canopy.
  extFacadeBox(x - 71, x - 24, z - 24, z + 1, y, 19, 0x934e39, M_FACADE, 2, 0xb99f79, b.id, nr, 6);
  if (nr) extRooftopKit(x - 70, x - 25, z - 23, z, 19.55f, b.id, true);
  extGrindLedge({x - 71, y, z + 1}, {x - 24, y + .95f, z + 5}, 0x9a8e7c, 0x483e30, "Rice Dock", nr);
  extCanopy(x - 47.5f, z + 3, 5.8f, 23, 2.2f, 0x355548, nr);
  sign({x - 68, 11, z + 1.3f}, {41, 0, 0}, {0, 7.7f, 0}, lm_pacific_plate, .17f);
  indTrailers({x - 70, y, z + 6}, 5, 8, 1, 10, nr);
  if (nr) {
    docks({x - 70, y + .95f, z + 1.2f}, {1, 0, 0}, {0, 0, 1}, 45, 5, 4, 4, 1);
    for (int i = 0; i < 5; ++i) {
      prop(PR_CRATES, {x - 69 + i * 9.f, y + .95f, z + 4});
      extWarmLight({x - 65 + i * 9.f, 5, z + 4}, 10);
    }
    for (float dx : {1.f, 7.f}) line(x + dx, z - 26, x + dx, z + 26, .15f, 0xe9b547, y + .015f);
  }
}

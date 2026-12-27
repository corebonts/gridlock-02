// A westbound cross-dock facing the tunnel works, then a cold-storage
// warehouse and packing house on the next block towards Ninth Avenue.
inline static vec4 lm_freight_name[3];

void lm_hudson_freight_paint() {
  const char *names[] = {"HUDSON FREIGHT", "WEST 33 COLD STORAGE", "EMPIRE PACKING"};
  const char *sub[] = {"BONDED WAREHOUSE   *   RECEIVING", "ICE   *   MEAT   *   PRODUCE", "CARTONS & CRATES   *   SINCE 1927"};
  for (int i = 0; i < 3; ++i)
    lm_freight_name[i] = gAtlas.add(448, 96, [&](Paint &p) {
      p.all(i == 2 ? 0x69312a : 0x233d4a);
      p.frame(0xc5b69a, 3, 3);
      p.text(names[i], F_IMPACT, 48, 224, 60, 0xefe8d7, 416);
      p.text(sub[i], F_COND, 20, 224, 22, 0xe7b951, 400);
    });
}

void lm_hudson_freight_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz, y = CURB + .025f;
  extBox({pad.x0, CURB, pad.z0}, {pad.x1, y, pad.z1}, S(0x65625b, M_ASPHALT, .92f), SF_CONCRETE, nr);
  if (b.i == A11) {
    // Keep the centreline clear through the shed and under the travelling crane.
    indDriveThruWarehouse({x - 30, y, z}, 76, 31, 9.5f, true, 0x687679, nr, &lm_freight_name[0]);
    indYardCrane({x + 41, y, z}, 36, 14, true, 0x9f542c, nr);
    indStacks({x + 18, y, z - 15}, 4, 3, 3, 11, nr);
    indStacks({x + 18, y, z + 6}, 4, 3, 2, 19, nr);
    for (float dz : {-18.f, 18.f}) {
      extGrindLedge({x + 16, y, z + dz - .3f}, {x + 67, y + .28f, z + dz + .3f}, 0x807970, 0x4c423c, "Crane Track", nr);
      if (nr) line(x - 72, z + dz / 6, x + 72, z + dz / 6, .14f, 0xddac39, y + .012f);
    }
    sign({x - 42, y + 6, z + 16.1f}, {24, 0, 0}, {0, 3.8f, 0}, lm_freight_name[0], .15f);
  } else {
    indSawtoothFactory({x + 32, y, z - 10}, 78, 28, 11, 8, 0x884638, true, nr, &lm_freight_name[2]);
    indTrailers({x + 4, y, z + 6}, 7, 8, 1, 7, nr);
    extFacadeBox(x - 72, x - 23, z - 23, z + 9, y, 23, 0x9b745c, M_FACADE, 2, 0xa49982, b.id, nr, 6);
    extRooftopKit(x - 72, x - 23, z - 23, z + 9, 23.55f, b.id, nr);
    sign({x - 67, 8, z + 9.3f}, {39, 0, 0}, {0, 6, 0}, lm_freight_name[1], .13f);
    extGrindLedge({x - 71, y, z + 9}, {x - 24, y + .86f, z + 13}, 0x887e6e, 0x493f35, "Ice Dock", nr);
    extCanopy(x - 47.5f, z + 11, 5.6f, 23, 2, 0x344c51, nr);
    if (nr) {
      docks({x - 70, y + .86f, z + 9.2f}, {1, 0, 0}, {0, 0, 1}, 45, 5, 4, 4, 1);
      for (int i = 0; i < 5; ++i) {
        prop(i % 2 ? PR_BOLLARD : PR_CRATES, {x - 69 + i * 9.f, y + .86f, z + 12});
        extWarmLight({x - 65 + i * 9.f, 5, z + 12}, 10);
      }
    }
  }
  indHighMastLight({x + 71, y, z + 21}, 15, nr);
  if (nr) {
    prop(PR_DUMPSTER, {x - 70, y, z + 21}, PI);
    prop(PR_FLOOD_POLE, {x - 72, y, z - 24});
  }
}

// The Kingswell Grand, Park Avenue at 49th Street
inline static vec4 lm_kingswell_grand_tSign, lm_kingswell_grand_tService;

void lm_kingswell_grand_paint() {
  lm_kingswell_grand_tSign = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x30231c);
    p.frame(0xc39652, 4, 3);
    p.text("THE KINGSWELL GRAND", F_COPPER, 46, 256, 57, 0xffdc90, 478);
    p.text("PARK AVENUE  *  EST. 1929", F_HELV, 16, 256, 21, 0xe7bd75, 410);
  });
  lm_kingswell_grand_tService = gAtlas.add(256, 64, [](Paint &p) {
    p.all(0x263531);
    p.text("HOTEL RECEIVING", F_COND, 33, 128, 33, 0xeee2be, 236);
  });
}

void lm_kingswell_grand_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float west = pad.x0 + 13, east = pad.x1 - 3;
  const float cx = (west + east) / 2, cz = pad.cz;
  const float hw = (east - west) / 2, hd = pad.d / 2 - 1;
  const Finish stone = S(0xd8d0be, M_STONE, .82f, 0, 1);
  const Finish bronze = S(0x58402c, M_METAL, .34f, 0, .8f);
  const Finish brass = S(0xc19552, M_METAL, .24f, 0, .9f);
  const Finish silver = S(0xcbd0cc, M_METAL, .32f, 0, .8f);
  const Finish amber = S(0xffcd76, M_GLOW, .42f, .68f);
  const Finish glass = S(0x344044, M_PANE, .08f);
  auto box = [&](float x, float z, float w, float d, float bottom, float top, Finish f, int surf = -1) {
    extBox({x-w, bottom, z-d}, {x+w, top, z+d}, f, surf, nr);
  };

  // Projecting piers frame recessed window strips on each setback.
  auto tier = [&](float x, float w, float d, float y, float top, int bays) {
    extFacadeBox(x-w, x+w, cz-d, cz+d, y, top, 0xc9bfa8, M_FACADE, 2,
                 0xb8ae9c, b.id + int(y), nr, y == CURB ? 6.8f : 0.f);
    for (int s : {-1, 1}) {
      for (int i = 0; i <= bays; i += nr ? 1 : 2)
        box(x-w+.55f+(2*w-1.1f)*i/bays, cz+s*d, .51f, .36f, y, top-.3f, stone);
      for (int i = 1; i < 8; i += nr ? 1 : 2)
        box(x+s*w, cz+d*(i/4.f-1), .38f, .5f, y, top-.3f, stone);
    }
  };
  tier(cx, hw, hd, CURB, 32, 24);
  tier(cx, hw-4, hd-3, 32, 45, 22);
  tier(cx, hw-12, hd-6, 45, 56, 20);

  for (int side : {-1, 1}) {
    float x = cx + side*31;
    tier(x, 20, 18, 56, 75, 8);
    tier(x, 16, 15, 75, 111, 6);
    tier(x, 13, 12, 111, 122, 6);
    tier(x, 10, 9, 122, 129, 4);
    // Fluted silver lanterns with gold reveals and a tapered central finial.
    for (int i = 0; i < 3; ++i) {
      float r = 8-2*i, y = 129+4*i;
      box(x, cz, r, r, y, y+4, silver, SF_METAL);
      box(x, cz, r+.12f, r+.12f, y+3, y+3.65f, amber);
      for (int s : {-1, 1})
        for (int k = -2; k <= 2; k += nr ? 1 : 2) {
          box(x+s*r, cz+k*r/3, .26f, .36f, y, y+4.6f, silver);
          box(x+k*r/3, cz+s*r, .36f, .26f, y, y+4.6f, silver);
        }
    }
    MB m = mb();
    m.st = brass;
    m.cyl({x,141,cz}, {x,145,cz}, 3.8f, .25f, 8);
    if (nr) {
      for (int s : {-1, 1}) extWarmLight({x,130,cz+s*10}, 16);
    }
  }

  // Bronze-framed street windows and cross-street ballroom entrances.
  for (int s : {-1, 1}) {
    float z = cz+s*hd;
    for (int i = 0; i < 24; ++i) {
      float x = cx+(i-11.5f)*(2*hw-1.1f)/24;
      box(x, z+s*.16f, 1.94f, .05f, .35f, 5.9f, bronze);
      if (nr) {
        box(x, z+s*.23f, 1.78f, .04f, .53f, 5.7f, glass);
        box(x, z+s*.29f, .05f, .04f, .5f, 5.8f, brass);
        box(x, z+s*.29f, 1.82f, .04f, 4, 4.12f, brass);
      }
    }
    box(cx, z+s*.55f, 6, .44f, 4.3f, 5.95f, bronze);
    sign({cx-s*5.7f,4.4f,z+s*1.01f}, {s*11.4f,0,0}, {0,1.45f,0}, lm_kingswell_grand_tSign, .25f);
    if (nr) extWarmLight({cx,4,z+s*1.8f}, 12);
  }

  // Lexington receiving bay and tall lobby windows on both avenues.
  for (int i = -4; i <= 4; ++i) {
    float z = cz+i*hd/4.5f;
    if (i) box(east+.22f, z, .13f, 2, .65f, 5.6f, glass);
    if (i < -1 || i > 1) box(west-.22f, z, .13f, 2, .65f, 5.6f, glass);
  }
  box(east+.25f, cz, .2f, 3, CURB, 4.8f, S(0x555650, M_METAL, .5f));
  if (nr)
    for (int i = 1; i < 16; ++i) box(east+.46f, cz, .03f, 3, i*.29f, i*.29f+.04f, bronze);
  sign({east+.5f,5,cz+3}, {0,0,-6}, {0,1.4f,0}, lm_kingswell_grand_tService);

  // Park Avenue porte-cochere. Keep the north-south cab lane open.
  extPlaza(pad.x0, west, pad.z0, pad.z1, CURB+.025f, 0x908b82, nr);
  box(west-6, cz, 6, 10, 4.6f, 6.4f, bronze, SF_METAL);
  for (float y : {4.59f, 6.3f}) box(west-6, cz, 6.1f, 10.1f, y, y+.14f, brass);  // under the canopy, not in its face
  sign({west-12.04f,4.77f,cz-8}, {0,0,16}, {0,1.5f,0}, lm_kingswell_grand_tSign, .3f);
  for (int s : {-1, 1}) {
    box(west-11, cz+s*9, .38f, .38f, CURB, 4.6f, bronze, SF_METAL);
    extGrindLedge({west-4.8f,CURB,cz+s*17-4}, {west-3.6f,CURB+.58f,cz+s*17+4},
                  0x857f76, 0x655441, "Kingswell Ledge", nr);
    if (!nr) continue;
    box(west-11, cz+s*9, .42f, .42f, 3, 4.2f, amber);
    extWarmLight({west-10,3.8f,cz+s*8}, 13);
    extWarmLight({west-3,4,cz+s*4}, 11);
    for (int i = 1; i <= 5; ++i)
      box(west-2*i, cz+s*5, .28f, .28f, 4.52f, 4.61f, amber);
  }
  if (!nr) return;
  MB m = mb();
  for (int i = -1; i <= 1; ++i) {
    float z = cz+i*4.4f;
    box(west-2.6f, z, 2.45f, 1.55f, CURB+.03f, CURB+.05f, S(0x802337, M_CLOTH, .82f));
    vec3 base{west-.6f,CURB,z}, cap{west-.6f,3.4f,z};
    m.st = glass;
    m.cyl(base, cap, 1.45f, 1.45f, 20);
    m.st = brass;
    m.cyl(cap, {west-.6f,3.75f,z}, 1.55f, 1.55f, 20);
    for (int k = -2; k <= 2; k += nr ? 1 : 2) {
      vec3 offset{-1.46f*cosf(k*.61f),0,1.46f*sinf(k*.61f)};
      m.cyl(base+offset, cap+offset, .055f, .055f, 8);
    }
    solidBox({west-2,CURB,z-1.4f}, {west,3.75f,z+1.4f}, SF_METAL);
  }
}

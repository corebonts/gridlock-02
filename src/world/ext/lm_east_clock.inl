// East Side Savings, 48th Street. A copper dome in front of a four-dial campanile.
inline static vec4 lm_east_clock_face, lm_east_clock_bank;

void lm_east_clock_paint() {
  lm_east_clock_face = gAtlas.add(256, 256, [](Paint &p) {
    p.all(0x45473c);
    p.disc(0xd3a555, 128, 128, 126);
    p.disc(0xffedb5, 128, 128, 119);
    for (int i = 0; i < 60; ++i) {
      float a = TAU*i/60, r = i%5 ? 108 : 91;
      p.line(0x342d25, 128+r*cosf(a), 128+r*sinf(a), 128+113*cosf(a), 128+113*sinf(a), i%5 ? 2 : 7);
    }
    p.line(0x302a22, 128, 128, 69, 167, 10);
    p.line(0x302a22, 128, 128, 212, 177, 6);
    p.disc(0xb8833d, 128, 128, 9);
  });
  lm_east_clock_bank = gAtlas.add(512, 80, [](Paint &p) {
    p.all(0x31463f);
    p.frame(0xc9aa6a, 4, 3);
    p.text("EAST SIDE SAVINGS", F_COPPER, 45, 256, 41, 0xffdf96, 472);
  });
}

void lm_east_clock_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  float x = pad.cx, z = pad.cz-12, hall = pad.cz+6;
  auto stone = S(0xd8c9ab, M_STONE, .82f, 0, 1);
  auto copper = S(0x51746b, M_METAL, .54f, 0, .6f);
  MB m = mb();
  extPlaza(x-26, x+26, pad.z0, pad.z1, CURB+.02f, 0xaaa396, nr);
  const ExtTier shaft[] = {{25,14,0,38}, {17,13,38,61}, {12,12,61,103}, {10,10,103,109}};
  extSetbackTower(x, z, shaft, 4, 0xcaba98, 0xe0d4b8, M_FACADE, 1, b.id, nr);
  extBox({x-9,109,z-9}, {x+9,126,z+9}, stone, SF_CONCRETE, nr);
  for (int s : {-1,1}) {
    sign({x-s*7,110.5f,z+s*9.05f}, {s*14.f,0,0}, {0,14,0}, lm_east_clock_face, .24f);
    sign({x+s*9.05f,110.5f,z+s*7}, {0,0,-s*14.f}, {0,14,0}, lm_east_clock_face, .24f);
    for (int t : {-1,1}) {
      float a = x+s*8, c = z+t*8;
      extBox({a-.6f,109,c-.6f}, {a+.6f,128,c+.6f}, stone, -1, nr);
    }
    // Side wings frame the forecourt.
    float w = x+s*50;
    extFacadeBox(w-23, w+23, pad.z0+1, pad.z1-3, CURB, 30, 0x996145, M_FACADE, 3, 0xb9a888, b.id+s, nr, 5);
    extFacadeBox(w-20, w+20, pad.z0+5, pad.z1-7, 30, 40, 0xb3936c, M_FACADE, 3, 0xcab899, b.id+s, nr, 0);
    for (int i = -4; i <= 4; ++i) {
      float a = w+i*5;
      extBox({a-1.8f,.42f,pad.z1-2.85f}, {a+1.8f,4.4f,pad.z1-2.7f}, S(0x354241,M_METAL, .21f, 0, .48f), -1, nr);
    }
    extCanopy(w, pad.z1-1.8f, 4, 6, 1.2f, 0x284838, nr);
    extGrindLedge({x+s*20-1,CURB,hall-3}, {x+s*20+1,.73f,hall+10}, 0x948e80, 0x625e51, "Savings Ledge", nr);
    if (nr) {
      extRooftopKit(w-18,w+18,pad.z0+6,pad.z1-8,40,b.id+s,nr);
      extWarmLight({w,3.8f,pad.z1-1},12);
      extWarmLight({x+s*7,5,hall+14},15);
      prop(PR_LANTERN,{x+s*14,CURB,hall+14},0);
    }
  }
  m.st = copper;
  m.cyl({x,126,z},{x,137,z},10,3,8);
  m.st = S(0xc89b54,M_METAL,.24f,0,.8f);
  m.cyl({x,137,z},{x,145,z},1.6f,.12f,8);
  if (nr) {
    solidBox({x-6,126,z-6},{x+6,137,z+6},SF_METAL);
    solidBox({x-1.2f,137,z-1.2f},{x+1.2f,145,z+1.2f},SF_METAL);
  }

  // Drum, colonnade, and concentric granite steps.
  auto drum = [&](float y, float top, float r, Finish f) {
    m.st = f;
    m.cyl({x,y,hall},{x,top,hall},r,r,32);
    if (nr) solid(SOL_CYL,{x,0,hall},{r,0,r},0,y,top,top,SF_CONCRETE);
  };
  for (int i = 0; i < 5; ++i) drum(CURB+i*.16f,CURB+(i+1)*.16f,17-i*.65f,stone);
  drum(CURB+.8f,13,10,S(0x49453b,M_METAL,.45f));
  // Recessed bronze doors behind the front pair of columns.
  extBox({x-1.6f,.94f,hall+9.8f},{x+1.6f,6,hall+10.12f},S(0x926f41,M_METAL,.3f),-1,nr);
  for (int s : {-1,1}) {
    float u = x+s*.74f;
    extBox({u-.65f,1.3f,hall+10.13f},{u+.65f,5.7f,hall+10.2f},S(0x32403d,M_METAL, .21f, 0, .48f),-1,nr);
  }
  for (int i = -6; i <= 5; ++i) {
    float a = (i+.5f)*PI/12, u = x+13*sinf(a), v = hall+13*cosf(a);
    m.st = stone;
    m.cyl({u,.94f,v},{u,13,v},.77f,.64f,12);
    if (nr) {
      m.cyl({u,12,v},{u,13,v},.68f,1.15f,12);
      m.cyl({u,.94f,v},{u,1.6f,v},1,.86f,12);
      solid(SOL_CYL,{u,0,v},{.8f,0,.8f},0,.94f,13,13,SF_CONCRETE);
    }
  }
  drum(13,16,14.4f,stone);
  sign({x-8,13.2f,hall+14.45f},{16,0,0},{0,2.5f,0},lm_east_clock_bank,.14f);
  m.st = copper;
  for (int i = 0; i < 6; ++i) {
    float a = i*.22f;
    m.cyl({x,16+9*sinf(a),hall},{x,16+9*sinf(a+.22f),hall},13*cosf(a),13*cosf(a+.22f),32);
  }
  if (nr) {
    solid(SOL_CYL,{x,0,hall},{11,0,11},0,16,21.5f,21.5f,SF_METAL);
    solid(SOL_CYL,{x,0,hall},{7,0,7},0,21.5f,24.6f,24.6f,SF_METAL);
  }
  drum(24.6f,27,3.3f,stone);
  m.st = copper;
  m.cyl({x,27,hall},{x,30,hall},4,0,16);
}

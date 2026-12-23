// The Daily Globe, 42nd Street. Printing plant, newsroom and white Deco tower.
inline static vec4 lm_daily_globe_name, lm_daily_globe_press;

void lm_daily_globe_paint() {
  lm_daily_globe_name = gAtlas.add(512, 128, [](Paint &p) {
    p.all(0xc8bda2);
    p.frame(0x736448, 5, 3);
    p.disc(0x324646, 64, 64, 49);
    for (int i = -1; i <= 1; ++i) {
      p.line(0xe4c579, 24, 64+i*19, 104, 64+i*19, 3);
      p.line(0xe4c579, 64+i*16, 23, 64+i*16, 105, 3);
    }
    p.text("THE DAILY GLOBE", F_COPPER, 48, 307, 74, 0x282e2e, 371);
    p.text("MORNING EDITION   *   NEW YORK", F_COND, 20, 307, 34, 0x685033, 346);
  });
  lm_daily_globe_press = gAtlas.add(256,64,[](Paint &p) {
    p.all(0x243b41);
    p.text("PRESS  *  DISPATCH", F_COND, 29, 128, 33, 0xffebbf, 238);
  });
}

void lm_daily_globe_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  float x = pad.cx, z = pad.cz-5, front = z+19;
  auto white = S(0xe1dac6, M_BRICK, .91f);
  auto granite = S(0x676863, M_STONE, .81f, 0, 1);
  auto metal = S(0x293535, M_METAL, .34f, 0, .7f);
  auto glass = S(0x42545b, M_METAL, .21f, 0, .48f);
  extPlaza(x-35,x+35,front,pad.z1,CURB+.02f,0x9e9788,nr);

  // The deep window bays narrow toward the mast.
  const ExtTier tiers[] = {{34,19,0,29},{29,18,29,53},{23,16,53,82},
                           {18,14,82,121},{13,11,121,139},{8,7,139,145}};
  for (auto t : tiers) {
    float base = t.y0 == 0 ? 9 : t.y0;
    extFacadeBox(x-t.hw,x+t.hw,z-t.hd,z+t.hd,CURB+t.y0,CURB+t.y1,
                 0x605e55,M_FACADE,2,0xe1dcca,b.id+int(base),nr,t.y0 == 0 ? 9 : 0);
    for (int s : {-1,1}) {
      float v = z+s*t.hd, u = x+s*t.hw;
      int count = int(t.hw/2);
      for (int i = -count; i <= count; ++i) {
        float a = x+i*(t.hw-.53f)/count;
        extBox({a-.51f,base,v-.43f},{a+.51f,t.y1+.9f,v+.43f},white,-1,nr);
      }
      for (int i = -5; i <= 5; i += nr ? 1 : 2) {
        float a = z+i*t.hd/6;
        extBox({u-.4f,base,a-.44f},{u+.4f,t.y1+.9f,a+.44f},white,-1,nr);
      }
    }
  }
  MB m = mb();
  m.st = metal;
  m.cyl({x,145,z},{x,158,z},.45f,.1f,8);
  m.st = S(0xda4529,M_GLOW,.4f,.7f);
  m.cyl({x,158,z},{x,158.6f,z},.26f,.26f,8);

  for (int s : {-1,1}) {
    float w = x+s*54.5f, f = pad.z1-3;
    extFacadeBox(w-19.5f,w+19.5f,pad.z0+1,f,CURB,24,0x8e5840,M_FACADE,1,0xb7aa96,b.id+s,nr,6);
    extFacadeBox(w-16,w+16,pad.z0+4,f-4,24,33,0x955e47,M_BRICK,0,0xada396,b.id+s,nr,0);
    for (int i = -2; i <= 2; ++i) {
      float u = w+i*7.5f;
      extBox({u-3,CURB,f+.15f},{u+3,4.7f,f+.35f},metal,-1,nr);
      if (nr)
        for (int j = 1; j <= 13; ++j)
          extBox({u-3,j*.33f,f+.35f},{u+3,j*.33f+.07f,f+.43f},granite,-1,nr);
    }
    sign({w-5,4.8f,f+.4f},{10,0,0},{0,1.3f,0},lm_daily_globe_press,.16f);
    extGrindLedge({x+s*21-7,CURB,front+6},{x+s*21+7,.72f,front+7.25f},0x817e78,0x41494b,"Late Edition",nr);
    for (int i = 0; i < 5; ++i) {
      float u = x+s*(12+i*4.6f);
      extBox({u-1.6f,1,front+.18f},{u+1.6f,7.8f,front+.3f},glass,-1,nr);
    }
    if (nr) {
      extRooftopKit(w-15,w+15,pad.z0+5,f-5,33,b.id+s,nr);
      extWarmLight({w,5,f+1},11);
      extWarmLight({x+s*6,5,front+4},14);
      prop(PR_BIKERACK,{x+s*31,CURB,front+4},0);
    }
  }
  for (int i = 0; i < 5; ++i)
    extBox({x-9,CURB,front},{x+9,.34f+i*.17f,front+5-i*.7f},granite,SF_CONCRETE,nr,true);
  for (int i = -2; i <= 2; ++i) {
    float u = x+i*3;
    extBox({u-1.35f,1,front+.15f},{u+1.35f,5,front+.32f},glass,-1,nr);
    extBox({u-.06f,1,front+.33f},{u+.06f,5,front+.43f},metal,-1,nr);
  }
  extBox({x-9,5,front},{x+9,9,front+1},granite,SF_CONCRETE,nr);
  sign({x-8,5.1f,front+1.04f},{16,0,0},{0,3.8f,0},lm_daily_globe_name,.12f);
}

// 47th Street jewelers and a covered pedestrian cut through to 48th.
inline static vec4 lm_diamond_arcade_shop[4], lm_diamond_arcade_title, lm_diamond_arcade_clock;

void lm_diamond_arcade_paint() {
  const char *names[] = {"CUT & CARAT", "GOLDEN MINUTE", "47TH ST. SILVER", "LOU'S WATCH REPAIR"};
  for (int i = 0; i < 4; ++i)
    lm_diamond_arcade_shop[i] = gAtlas.add(256,64,[&](Paint &p) {
      p.all(i%2 ? 0x512329 : 0x183630);
      p.frame(0xc9a458,3,2);
      p.text(names[i],F_COND,30,128,34,0xffedb2,230);
    });
  lm_diamond_arcade_title = gAtlas.add(512,96,[](Paint &p) {
    p.all(0x202c2b);
    p.frame(0xc59c52,4,3);
    p.text("DIAMOND ARCADE",F_COPPER,45,256,50,0xffdf8d,472);
  });
  lm_diamond_arcade_clock = gAtlas.add(128,128,[](Paint &p) {
    p.all(0x28322f);
    p.disc(0xe5bd67,64,64,63);
    p.disc(0xffefc9,64,64,56);
    for (int i = 0; i < 12; ++i) p.disc(0x35312b,64+49*cosf(i*PI/6),64+49*sinf(i*PI/6),3);
    p.line(0x30271e,64,64,41,90,6);
    p.line(0x30271e,64,64,105,63,4);
  });
}

void lm_diamond_arcade_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  float x = pad.cx, z = pad.cz, d = pad.d/2-5;
  auto brass = S(0xc19a4d,M_METAL,.24f,0,.92f);
  auto iron = S(0x23302c,M_METAL,.36f,0,.6f);
  auto glass = S(0x374443,M_METAL, .21f, 0, .48f);
  auto glow = S(0xffdd94,M_GLOW,.46f,.62f);
  MB m = mb();
  extPlaza(x-5,x+5,pad.z0,pad.z1,CURB+.03f,0x998e7c,nr);
  extFacadeBox(x-5,x+5,z-d,z+d,9,28,0xad9678,M_FACADE,1,0xc3b496,b.id,nr,0);
  extBox({x-5,8.7f,z-d},{x+5,9,z+d},iron,SF_METAL,nr);
  const unsigned colors[] = {0xc6b796,0x8c5340,0xb7a58d,0x996c50};
  for (int s : {-1,1}) {
    for (int i = 0; i < 4; ++i) {
      float u = x+s*(13.5f+i*17), h = 35+((i*3+s+2)%5)*6;
      extFacadeBox(u-8.5f,u+8.5f,z-d,z+d,CURB,h,colors[i],M_FACADE,i,0xb9ac94,b.id+i+s,nr,5.6f);
      extFacadeBox(u-7,u+7,z-d+4,z+d-4,h,h+7,colors[i],M_FACADE,i,0xcbbba1,b.id+i+s,nr,0);
      if (nr) extRooftopKit(u-6,u+6,z-d+5,z+d-5,h+7,b.id+i+s,nr);
      for (int t : {-1,1}) {
        float v = z+t*d;
        for (int j : {-1,1}) {
          float a = u+j*4;
          extBox({a-3.68f,.42f,v-.27f},{a+3.68f,3.8f,v+.27f},glass,-1,nr);
          sign({a-t*3.75f,3.88f,v+t*.45f},{t*7.5f,0,0},{0,1.56f,0},lm_diamond_arcade_shop[(i*2+(j+1)/2+(s+1)/2)%4],.26f);
          if (!nr) continue;
          for (int k = -1; k <= 1; ++k) {
            float q = a+k*2;
            extBox({q-.06f,.42f,v-.34f},{q+.06f,3.8f,v+.34f},brass,-1,nr);
          }
          extBox({a-3.6f,3.55f,v-.35f},{a+3.6f,3.7f,v+.35f},glow,-1,nr);
        }
        if (nr) {
          extWarmLight({u,4,v+t*1.6f},9);
          extBox({u-1,6,v-.48f},{u+1,13,v+.48f},iron,-1,nr);
          m.st = brass;
          for (int k : {-1,1}) {
            m.cyl({u,7,v+t*.53f},{u+k*.9f,9.5f,v+t*.53f},.1f,.1f,6);
            m.cyl({u,12,v+t*.53f},{u+k*.9f,9.5f,v+t*.53f},.1f,.1f,6);
          }
        }
      }
    }
    float v = z+s*(d+.6f);
    sign({x-s*7,9.3f,v},{s*14.f,0,0},{0,2.4f,0},lm_diamond_arcade_title,.24f);
    extGrindLedge({x+s*26-6,CURB,pad.z1-2},{x+s*26+6,.68f,pad.z1-.8f},0x867e72,0xaf9454,"Carat Ledge",nr);
  }
  // Ribbed brass vault and display cases along both passage walls.
  for (int i = -3; i <= 3; ++i) {
    if (!nr && i != -3 && i != 3) continue;
    float v = z+i*(d+.38f)/3;
    m.st = brass;
    for (int s : {-1,1}) {
      float u = x+s*4.65f;
      m.cyl({u,CURB,v},{u,4,v},.32f,.32f,10);
      if (nr) solid(SOL_CYL,{u,0,v},{.32f,0,.32f},0,CURB,4,4,SF_METAL);
    }
    for (int j = 0; j < 12; ++j) {
      auto arch = [&](float a) { return vec3{x+4.65f*cosf(a),4+4.65f*sinf(a),v}; };
      m.cyl(arch(j*PI/12),arch((j+1)*PI/12),.27f,.27f,8);
    }
    if (!nr) continue;
    extBox({x-.65f,8.2f,v-.65f},{x+.65f,8.68f,v+.65f},glow,-1,nr);
    extWarmLight({x,6,v},12);
    if (i < 3)
      for (int s : {-1,1}) {
        float u = x+s*4.76f;
        extBox({u-.16f,.6f,v+.65f},{u+.16f,4,v+6.7f},glass,-1,nr);
        // Brass shelves and velvet stands under the case lights.
        for (float h : {1.15f, 2.25f, 3.35f}) {
          extBox({u-.24f,h,v+.65f},{u+.24f,h+.065f,v+6.7f},brass,-1,nr);
          for (int j = 0; j < 5; ++j) {
            float q = v+1.3f+j*1.17f;
            m.st = S(0x612d34,M_CLOTH,.84f);
            m.cyl({u-s*.23f,h+.06f,q},{u-s*.23f,h+.47f,q},.12f,.25f,8);
            m.st = brass;
            m.cyl({u-s*.23f,h+.35f,q},{u-s*.23f,h+.39f,q},.24f,.25f,8);
          }
        }
        extBox({u-.22f,3.8f,v+.7f},{u+.22f,3.92f,v+6.6f},glow,-1,nr);
        sign({u-s*.2f,4.1f,v+3.7f-s*2.9f},{0,0,s*5.8f},{0,1.6f,0},lm_diamond_arcade_shop[(i+3)%4],.2f);
      }
  }
  float u = x-9, v = pad.z1-2;
  extBox({u-.55f,CURB,v-.55f},{u+.55f,.9f,v+.55f},iron,SF_METAL,nr);
  m.st = brass;
  m.cyl({u,.9f,v},{u,4,v},.26f,.14f,12);
  extBox({u-1,3.7f,v-.28f},{u+1,5.7f,v+.28f},iron,-1,nr);
  for (int s : {-1,1})
    sign({u-s,3.7f,v+s*.3f},{s*2.f,0,0},{0,2,0},lm_diamond_arcade_clock,.28f);
}

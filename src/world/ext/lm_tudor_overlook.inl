// Red brick apartment courts around a raised garden on East 42nd.
inline static vec4 lm_tudor_overlook_plaque;

void lm_tudor_overlook_paint() {
  lm_tudor_overlook_plaque = gAtlas.add(384,96,[](Paint &p) {
    p.all(0x243b30);
    p.frame(0xc7ac70,5,3);
    p.text("TUDOR OVERLOOK",F_COPPER,38,192,60,0xf2da9b,350);
    p.text("GARDEN COURT   *   1927",F_HELV,17,192,24,0xe3ce9a,320);
  });
}

void lm_tudor_overlook_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  float x = pad.cx, z = pad.cz, f = pad.z1-3;
  auto stone = S(0xc6b79c,M_STONE,.87f,0,1);
  auto brick = S(0x874432,M_BRICK,.9f);
  auto slate = S(0x474848,M_ROOF,.94f);
  auto pane = S(0x2d3935,M_METAL, .21f, 0, .48f);
  MB m = mb();
  extFacadeBox(x-25,x+25,pad.z0+1,z-10,CURB,24,0xa05d40,M_FACADE,1,0xc0ad90,b.id,nr,5);
  extBox({x-25,CURB,z-10},{x+25,1.52f,z+16},stone,SF_CONCRETE,nr);
  extPlaza(x-25,x+25,z-10,z+16,1.56f,0xaaa18d,nr);
  for (int i = 0; i < 8; ++i)
    extBox({x-7,CURB,z+16},{x+7,CURB+(8-i)*.1775f,z+16+(i+1)*.52f},stone,SF_CONCRETE,nr,true);
  sign({x-7,5.3f,z-9.78f},{14,0,0},{0,3.5f,0},lm_tudor_overlook_plaque,.12f);
  for (int i = -1; i <= 1; ++i)
    extBox({x+3*i-1.3f,1.56f,z-9.84f},{x+3*i+1.3f,5,z-9.65f},pane,-1,nr);

  for (int s : {-1,1}) {
    float w = x+s*49.5f;
    extFacadeBox(w-24,w+24,pad.z0+1,f,CURB,37,0x914b36,M_FACADE,1,0xbca88e,b.id+s,nr,5);
    extFacadeBox(w-20,w+20,z-18,z+18,37,54,0x894435,M_FACADE,1,0xbca88e,b.id+s,nr,0);
    extFacadeBox(w-13,w+13,z-13,z+13,54,66,0x884433,M_FACADE,1,0xcdbb97,b.id+s,nr,0);
    // Stepped gables flanking a slate roof, with paired chimney pots.
    for (int i = 0; nr && i < 6; ++i) {  // under the slate slopes
      float hw = 12-i*2;
      solidBox({w-hw,66,z-12},{w+hw,66+(i+.5f)*8/6,z+12},SF_CONCRETE);
    }
    for (int t : {-1,1}) {
      float u = w+t*11;
      for (int i = 0; i < 8; ++i) {
        float a = z+t*12;
        extBox({w-13+i*1.5f,66.f+i,a-1},{w+13-i*1.5f,66.99f+i,a+1},brick,SF_BRICK,nr);
        extBox({w-13.2f+i*1.5f,66.8f+i,a-1.1f},{w+13.2f-i*1.5f,67.f+i,a+1.1f},stone,SF_CONCRETE,nr);
      }
      extBox({u-1.4f,66,z-3},{u+1.4f,75.99f,z+3},brick,SF_BRICK,nr);
      extBox({u-1.6f,75,z-3.2f},{u+1.6f,76,z+3.2f},stone,SF_CONCRETE,nr);
      for (int j : {-1,1})
        extBox({u-.65f,76,z+j*1.5f-.65f},{u+.65f,77.5f,z+j*1.5f+.65f},brick,-1,nr);
      m.st = slate;
      vec3 a{w+t*12,66,z-t*12}, c{w+t*12,66,z+t*12};
      m.quad(c,a,{w,74,a.z},{w,74,c.z});
    }
    for (int i = -4; i <= 4; ++i) {
      float u = w+i*5.2f;
      extBox({u-1.65f,.4f,f+.13f},{u+1.65f,4.6f,f+.28f},pane,-1,nr);
      extBox({u-.1f,.4f,f+.29f},{u+.1f,4.6f,f+.4f},stone,-1,nr);
      if (nr)
        for (int j : {-1,1})
          extBox({u+j*2.35f-.18f,CURB,f},{u+j*2.35f+.18f,37,f+.51f},brick,-1,nr);
    }
    extCanopy(w,f+1.3f,3.6f,5,1.3f,0x204934,nr);
    sign({w-5,4,f+.62f},{10,0,0},{0,2.4f,0},lm_tudor_overlook_plaque,.12f);
    for (int i = -1; i <= 1; ++i) {
      float u = x+s*16, v = z+3+i*8;
      extPlanter({u-5,1.56f,v-2.6f},{u+5,2.14f,v+2.6f},0x9c9081,b.id+3*s+i,nr);
      if (nr) prop(PR_BENCH,{x+s*9,1.56f,v},s*PI/2);
    }
    extGrindLedge({x+s*16-8,1.56f,z+15},{x+s*16+8,2.1f,z+16},0xb6ab95,0x625e54,"Overlook Terrace",nr);
    if (nr) {
      extWarmLight({w,3.3f,f+2},12);
      for (int j : {-1,1}) {
        vec3 p{x+s*6,1.56f,z+4+j*10};
        prop(PR_LANTERN,p,0);
        extWarmLight(p+vec3{0,3,0},12);
      }
    }
  }
}

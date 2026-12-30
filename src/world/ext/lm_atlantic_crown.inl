// Atlantic Crown, 51st Street. Fluted limestone shaft and a silver sunburst lantern.
inline static vec4 lm_atlantic_crown_name, lm_atlantic_crown_eagle;

void lm_atlantic_crown_paint() {
  lm_atlantic_crown_name = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x28251e);
    p.frame(0xc69b59, 4, 3);
    p.text("ATLANTIC CROWN", F_COPPER, 48, 256, 59, 0xffdf96, 474);
    p.text("BANKING HALL   *   1933", F_HELV, 16, 256, 21, 0xe6bf77, 380);
  });
  lm_atlantic_crown_eagle = gAtlas.add(256, 128, [](Paint &p) {
    p.all(0x423629);
    for (int s : {-1, 1})
      for (int i = 0; i < 5; ++i) {
        float a = 128+s*(116-i*14), y = 116-i*14;
        p.poly(0xd0a361, {{128,y-25},{a,y},{a-s*12,y-15},{128,y-36}});
      }
    p.poly(0xe4be77, {{107,91},{128,114},{154,97},{136,94},{144,48},{128,9},{112,48}});
  });
}

void lm_atlantic_crown_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  const float x = pad.cx, z = pad.cz-3, front = z+22;
  const auto stone = S(0xd9cfb9, M_STONE, .83f, 0, 1);
  const auto bronze = S(0x5c432d, M_METAL, .34f, 0, .8f);
  const auto silver = S(0xc4c7c3, M_METAL, .33f, 0, .74f);
  const auto gold = S(0xffcd75, M_GLOW, .42f, .56f);
  const auto window = S(0x253139, M_METAL, .19f, 0, .53f);
  MB m = mb();
  // Local coordinates, half widths. Only substantial projections need separate collision.
  auto box = [&](float u, float v, float w, float d, float y, float top, Finish f, int surf = -1) {
    extBox({x+u-w,y,z+v-d},{x+u+w,top,z+v+d},f,surf,nr);
  };
  const ExtTier stages[] = {
    {72,22,0,37}, {59,21,37,61}, {43,20,61,89}, {34,19,89,126},
    {27,18,126,236}, {23,16,236,278}, {19,14,278,306}, {15,12,306,321}
  };
  for (auto t : stages) {
    float base = t.y0 == 0 ? 11 : t.y0;
    extFacadeBox(x-t.hw,x+t.hw,z-t.hd,z+t.hd,t.y0 == 0 ? CURB : t.y0,t.y1,
                 0xb7aa90,M_FACADE,2,0xd5c9b0,b.id+int(t.y1),nr,t.y0 == 0 ? 11 : 0);
    int n = nr ? int(t.hw/4) : 3;
    for (int s : {-1,1}) {
      for (int i = -n; i <= n; ++i) {
        float u = (t.hw-.75f)*i/n;
        box(u,s*t.hd,.64f,.57f,base,t.y1+1.3f,stone);
        if (nr) box(u,s*(t.hd+.57f),.15f,.08f,base,t.y1,bronze);
      }
      for (int i = -3; i <= 3; ++i)
        box(s*t.hw,(t.hd-.8f)*i/3,.57f,.65f,base,t.y1+1.27f,stone);  // under the corner piers of the other faces
    }
  }

  // Observation galleries and descending ranks of pointed metal fins.
  for (int i = 0; i < 3; ++i) {
    float r = 12-i*3, y = 321+i*9;
    box(0,0,r,r-2,y,y+8.98f,window,SF_METAL);  // its top stays under the silver band
    box(0,0,r+.5f,r-1.5f,y+1,y+2,gold);
    box(0,0,r+.6f,r-1.4f,y+7,y+9,silver);
    for (int s : {-1,1})
      for (int k = -2; k <= 2; ++k) {
        float u = k*(r-1)/2, v = s*(r-2);
        box(u,v,.6f,.68f,y,y+10,silver);
        box(s*r,k*(r-3)/2,.68f,.6f,y,y+10,silver);
        m.st = silver;
        m.cyl({x+u,y+10,z+v},{x+u,y+15-abs(k)*2,z+v},.9f,.06f,4);
      }
  }
  m.st = silver;
  m.cyl({x,348,z},{x,359,z},5.7f,1.8f,12);
  m.cyl({x,359,z},{x,384,z},1.8f,.2f,10);
  m.st = gold;
  m.cyl({x,384,z},{x,385,z},.31f,.31f,8);
  if (nr) {
    solidBox({x-3.8f,348,z-3.8f},{x+3.8f,359,z+3.8f},SF_METAL);
    solidBox({x-1.2f,359,z-1.2f},{x+1.2f,385,z+1.2f},SF_METAL);
  }

  extPlaza(pad.x0,pad.x1,front,pad.z1,CURB+.02f,0x928e85,nr);
  for (int s : {-1,1}) {
    // Tall banking windows on all four sides.
    for (int i = -11; i <= 11; ++i) {
      float u = i*6.f;
      box(u,s*22.25f,2.4f,.12f,abs(i) < 2 ? CURB : .9f,9.7f,window);
      if (nr) {
        box(u,s*22.42f,.085f,.07f,CURB,9.8f,bronze);
        for (float y : {4.3f,7.8f}) box(u,s*22.42f,2.4f,.07f,y,y+.14f,bronze);
      }
    }
    for (int i = -3; i <= 3; ++i) box(s*72.3f,i*5.7f,.2f,2.05f,.85f,9.8f,window);
    box(0,s*22.85f,10,1,5,7.7f,bronze,SF_METAL);
    sign({x-s*9.6f,5.15f,z+s*23.89f},{s*19.2f,0,0},{0,2.42f,0},lm_atlantic_crown_name,.24f);
    box(s*12,22.58f,2,1,CURB,14,bronze,SF_METAL);
    sign({x+s*12-1.94f,9,front+1.61f},{3.88f,0,0},{0,3.8f,0},lm_atlantic_crown_eagle,.15f);
    extGrindLedge({x+s*32-10,CURB,front+4},{x+s*32+10,.72f,front+5.4f},0x807d73,0x705238,"Crown Bank Ledge",nr);
    extPlanter({x+s*55-4,CURB,front+2},{x+s*55+4,.82f,front+6},0xaaa18e,b.id+s,nr);
    if (nr) {
      for (int i = 0; i < 3; ++i) box(s*12+(i-1)*.86f,23.65f,.14f,.12f,2,8,gold);
      extWarmLight({x+s*11,5,front+2.6f},14);
      extWarmLight({x+s*7,4,z-24},11);
      extWarmLight({x,323,z+s*13},22);
      prop(PR_BENCH,{x+s*46,CURB,front+3},0);
    }
  }
}

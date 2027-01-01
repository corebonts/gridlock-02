// Manhattan Broadcast Tower. West Side television studios and a 1960s relay mast.
inline static vec4 lm_broadcast_tower_station, lm_broadcast_tower_deck;

void lm_broadcast_tower_paint() {
  lm_broadcast_tower_station = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x1c3349);
    p.fill(0xb64527,0,0,104,96);
    p.text("9",F_IMPACT,77,52,48,0xffedcf,86);
    p.text("CITY NEWS",F_IMPACT,52,309,61,0xfff1d9,378);
    p.text("MANHATTAN   *   LIVE STUDIOS",F_COND,19,309,19,0xecc78d,365);
  });
  lm_broadcast_tower_deck = gAtlas.add(512, 96, [](Paint &p) {
    p.all(0x253c43);
    p.frame(0xd0bea1,4,2);
    p.text("MANHATTAN BROADCAST TOWER",F_COND,37,256,61,0xffedca,475);
    p.text("OBSERVATION DECK   *   TICKETS",F_HELV,17,256,24,0xf5bd6f,440);
  });
}

void lm_broadcast_tower_build(const Block &b, bool nr) {
  const ExtPad pad = extBlockBase(b, nr, 5.2f);
  float x = pad.cx, z = pad.cz;
  MB m = mb();
  auto concrete = S(0xb4afa3,M_STONE,.87f,0,.7f);
  auto steel = S(0x606669,M_METAL,.42f,0,.68f);
  auto white = S(0xe4ddca,M_METAL,.46f,0,.42f);
  auto red = S(0xad4029,M_METAL,.46f,0,.4f);
  auto pane = S(0x284552,M_METAL,.17f,0,.64f);
  auto amber = S(0xffcf83,M_GLOW,.46f,.58f);
  auto beacon = S(0xff4326,M_GLOW,.35f,.75f);
  auto ring = [&](float y, float top, float r, float end, Finish f) {
    m.st = f;
    m.cyl({x,y,z},{x,top,z},r,end,nr ? 40 : 16);
  };
  auto collision = [&](float y, float top, float r) {
    if (nr) solid(SOL_CYL,{x,0,z},{r,0,r},0,y,top,top,SF_CONCRETE);
  };
  extPlaza(x-26,x+26,pad.z0,pad.z1,CURB+.025f,0x93918a,nr);
  // Splayed structural legs around the circular ticket lobby.
  ring(CURB,7,10,10,pane);
  ring(7,8,11,11,white);
  collision(CURB,8,10);
  ring(8,68,9.5f,7,concrete);
  ring(68,275,7,4.6f,concrete);
  collision(8,68,9.5f);
  collision(68,275,7);
  for (int i = 0; i < 6; ++i) {
    float a = TAU*i/6, u = cosf(a), v = sinf(a);
    m.st = concrete;
    m.cyl({x+17*u,CURB,z+17*v},{x+6*u,63,z+6*v},2.4f,1.3f,10);
    if (nr) {
      for (int j = 0; j < 11; ++j) {
        float r = 16.5f-j, h = j*63.f/11, top = (j+1)*63.f/11;
        solid(SOL_CYL,{x+r*u,0,z+r*v},{2.4f-j*.1f,0,2.4f-j*.1f},0,h,top,top,SF_CONCRETE);
      }
      extWarmLight({x+13*u,3,z+13*v},13);
    }
  }

  // Twin rings of panoramic windows between spun metal deck skirts.
  ring(275,287,5,21,steel);
  ring(287,290,21,23,white);
  ring(290,292,23,23,red);
  ring(292,300,21,22,pane);
  ring(300,301,22.5f,22.5f,amber);
  ring(301,303,23,23,white);
  ring(303,310,21,20,pane);
  ring(310,312,22,22,red);
  ring(312,320,22,9,white);
  collision(275,320,23);
  if (nr) {
    for (int i = 0; i < 40; ++i) {
      float a = TAU*i/40, u = cosf(a), v = sinf(a);
      m.st = white;
      m.cyl({x+21*u,292,z+21*v},{x+22*u,300,z+22*v},.19f,.19f,6,false);
      m.cyl({x+21*u,303,z+21*v},{x+20*u,310,z+20*v},.19f,.19f,6,false);
      if (i%5 == 0) {
        m.st = beacon;
        m.cyl({x+21*u,312,z+21*v},{x+21*u,313.6f,z+21*v},.5f,.5f,8);
      }
    }
  }
  ring(320,352,7,4,steel);
  collision(320,352,8);
  collision(352,412,3);
  collision(412,472,1.5f);
  for (float y : {324.f,335.f,346.f}) {
    ring(y,y+2,11,11,white);
    ring(y+2,y+3,11,11,red);
    collision(y,y+3,11);
    if (nr)
      for (int i = 0; i < 6; ++i) {
        vec3 dir{cosf(i*PI/3),0,sinf(i*PI/3)}, base{x,y+5,z};
        m.st = white;
        m.cyl(base+dir*6,base+dir*10,1.3f,2.4f,12);
        m.st = steel;
        m.cyl(base+dir*10,base+dir*10.2f,2,2,12);
      }
  }
  // Alternating aviation paint and open diagonal trusses around the antenna.
  for (int i = 0; i < 10; ++i) {
    float y = 352+12*i, r = 4-.35f*i;
    Finish paint = i%2 ? white : red;
    ring(y,y+12,r*.68f,(r-.35f)*.68f,paint);
    ring(y,y+.6f,r,r,paint);
    if (nr) {
      for (int j = 0; j < 4; ++j) {
        vec3 a{cosf(j*PI/2),0,sinf(j*PI/2)}, c{-a.z,0,a.x};
        vec3 base{x,y,z}, top{x,y+12,z};
        m.st = paint;
        m.cyl(base+a*r,top+a*(r-.35f),.16f,.14f,6);
        m.cyl(base+a*r,top+c*(r-.35f),.1f,.1f,6);
        m.cyl(base+c*r,top+a*(r-.35f),.1f,.1f,6);
      }
    }
  }
  ring(472,475,.48f,.38f,beacon);

  // Sound stages with sawtooth service bays and separate street entrances.
  for (int s : {-1,1}) {
    float w = x+s*50, front = pad.z1-4;
    extFacadeBox(w-23,w+23,pad.z0+1,front,CURB,16,0x88503a,M_BRICK,0,0xa9a393,b.id+s,nr,6);
    extFacadeBox(w-20,w+20,z-19,z+14,16,29,0x557578,M_CURTAIN,0,0xbfb8ab,b.id+s,nr,0);
    for (int i = -3; i <= 3; ++i) {
      float u = w+i*6.2f;
      extBox({u-2.7f,.28f,front+.16f},{u+2.7f,5.7f,front+.34f},pane,-1,nr);
      extBox({u-.1f,.28f,front+.34f},{u+.1f,5.7f,front+.45f},white,-1,nr);
      extBox({u-2.7f,CURB,pad.z0+.4f},{u+2.7f,5.7f,pad.z0+.88f},steel,-1,nr);
    }
    extCanopy(w,front+1.6f,4.4f,9,1.6f,0x1e3549,nr);
    sign({w-12,7,front+.15f},{24,0,0},{0,4.5f,0},lm_broadcast_tower_station,.22f);
    sign({x-s*7,4,z+s*10.15f},{s*14.f,0,0},{0,2.7f,0},lm_broadcast_tower_deck,.22f);
    extGrindLedge({x+s*15-6,CURB,z+21},{x+s*15+6,.73f,z+22.4f},0x9a9287,0x555857,"Channel Nine",nr);
    extPlanter({x+s*21-2,CURB,z-23},{x+s*21+2,.84f,z-18},0x9b968d,b.id+s,nr);
    if (nr) {
      extWarmLight({w,4,front+2},14);
      extWarmLight({x,4,z+s*11},12);
      extRooftopKit(w-19,w+19,z-18,z+13,29,b.id+s,nr);
      prop(PR_BIKERACK,{w+14,CURB,front+2},0);
    }
  }
}

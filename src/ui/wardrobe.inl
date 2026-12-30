// Included in Front. Selection stays local until Apply. The pause input adapters
// already translate sticks, D-pad, mouse and touch into hits and normalized clicks.
int residence = 0, category = 0, row = 0;
PlayerOutfit draft;
float turn = 0;
Target studioTarget;
enum Rack { Style = 5, Color, Logo, Rotate, Reset, Cancel, Apply };
void openResidence(int i) {
  openPause();
  residence = i;
  spots.clear();
  go(RESIDENCE);
}
void selectCategory(int i) {
  category = i;
  turn = i == 2 ? 1.18f : i == 1 ? .74f : i == 3 && draft.style[3]==3 ? PI : i==4 ? 0 : .25f;
}
void openWardrobe() {
  draft = player.look.outfit;
  row = 0;
  selectCategory(0);
  spots.clear();
  go(OUTFIT);
}
Outfits::Gate lockedGear() const {
  PlayerOutfit checked = draft;
  return Outfits::validate(checked, Outfits::earned(missions.done, missions.beaten));
}
Act propertyInput(Input &in,int dy,int dx,bool ok,bool back,int clickId) {
  if (page == RESIDENCE) {
    int n = safehouseOwnedCount() ? 4 : 3;
    if (back || hero.heat>0 || !places.ownsHome(residence)) return RESUME;
    sel = (sel+dy+n)%n;
    if (clickId>=0 && clickId<n) { sel=clickId; ok=true; }
    if (dy || ok) tick_();
    if (!ok) return NOTHING;
    if (!sel) { openWardrobe(); return NOTHING; }
    if (sel==1) places.sleepAt(residence);
    if (sel==2 && n==4) safehouseSummonRide(HOMES[residence].p,safehouseOwnedCount()>1);
    return RESUME;
  }
  if (back) return RESUME;
  if (dy) {
    row = (row+dy+Apply+1)%(Apply+1);
    if (category==4 && (row==Color || row==Logo)) row=dy>0 ? Rotate : Style;
    if (row<5) selectCategory(row);
  }
  if (clickId>=0) {
    if (clickId<5) { selectCategory(clickId); row=clickId; }
    else if (category<4 && clickId>=50 && clickId<50+Outfits::logos(category)) { row=Logo; draft.logo[category]=clickId-50; }
    else if (category<4 && clickId>=30 && clickId<42) { row=Color; draft.color[category]=clickId-30; }
    else if (clickId>=10 && clickId<=19) { row=clickId/2; dx=clickId%2 ? 1 : -1; }
    else if (clickId>=60+Rotate && clickId<=Apply+60) { row=clickId-60; ok=true; }
  }
  if (in.hit[K_RESET]) { row=Reset; ok=true; }
  if (ok || dx || dy || clickId>=0) tick_();
  if (ok && row<5) { row=Style; return NOTHING; }
  if (ok && row==Cancel) return RESUME;
  if (ok && row==Reset) { draft=PlayerOutfit{}; selectCategory(category); }
  if (ok && row==Apply && lockedGear()) {
    unsigned mask=Outfits::earned(missions.done,missions.beaten);
    for(int i=0;i<5;i++){
      bool shape=!(mask & (1u<<Outfits::styles[i][draft.style[i]].gate));
      if(shape || (i<4 && !(mask & (1u<<Outfits::brands[draft.logo[i]].gate)))){
        selectCategory(i);
        row=shape ? Style : Logo;
        break;
      }
    }
    return NOTHING;
  }
  if (ok && row==Apply) {
    player.look=skaterLook(draft);
    if (!saves.off && !saves.put(true)) saves.due=.05f;
    return RESUME;
  }
  int step=dx ? dx : ok ? 1 : 0;
  auto cycle=[&](uint8_t &v,int n){ v=(v+step+n)%n; };
  if (row<=Style) {
    cycle(draft.style[category],Outfits::count[category]);
    if (step && category==3) selectCategory(3);
  }
  if (row==Color && category<4) cycle(draft.color[category],12);
  if (row==Logo && category<4) cycle(draft.logo[category],Outfits::logos(category));
  if (row==Rotate) turn+=step*PI/6;
  return NOTHING;
}
void propertyMenu() {
  using namespace Outfits;
  const auto yellow=C(Ink::CAB), white=C(Ink::PAPER), dark=C(Ink::NIGHT), gray=C(0xbab9ad);
  auto button=[&](float x,float y,float w,int id,const std::string &name,bool hot) {
    ink.box(x,y,w,48,3,hot?yellow:C(0x303036));
    ink.text(FN_CAPS,23,x+w*.5f,y+24,hot?dark:white,name,0);
    spots.push_back({x,y,w,48,id});
  };
  if (page==RESIDENCE) {
    float x=ink.W*.5f-236;
    ink.box(0,0,ink.W,720,0,C(Ink::NIGHT,.56f));
    ink.box(x-20,151,512,377,6,dark);
    ink.brush(x-38,160,554,84,yellow);
    ink.text(FN_STEN,36,x+236,201,dark,HOMES[residence].name,0);
    int n=safehouseOwnedCount()?4:3;
    for(int i=0;i<n;i++)
      button(x,260+i*61,472,i,i==0?"WARDROBE":i==1?"SLEEP  /  6 HOURS":i==n-1?"LEAVE":fmt("GARAGE  /  %s",safehouseNextRideName()),sel==i);
    return;
  }
  const char *names[]={"TOPS","TROUSERS","SHOES","HEADWEAR","SKATEBOARD"};
  int c=category;
  bool board=c==4;
  unsigned mask=earned(missions.done,missions.beaten);
  ink.brush(-54,15,534,78,yellow);
  ink.text(FN_STEN,49,32,52,dark,"WARDROBE");
  ink.text(FN_TAPE,17,389,54,dark,"FALL / 02",1);
  for(int i=0;i<5;i++){
    float y=102+i*42;
    if(i==c) ink.box(24,y,432,40,2,row==i?yellow:C(0x3e3b2e));
    auto col=row==i?dark:i==c?yellow:white;
    ink.text(FN_CAPS,24,42,y+20,col,names[i]);
    int have=0;
    for(int j=0;j<count[i];j++) have+=!!(mask & (1u<<styles[i][j].gate));
    bool pending=!(mask & (1u<<styles[i][draft.style[i]].gate)) ||
                 (i<4 && !(mask & (1u<<brands[draft.logo[i]].gate)));
    if (pending) ink.text(FN_CAPS,16,312,y+20,row==i?dark:yellow,"LOCKED",1);
    ink.text(FN_TAPE,18,437,y+20,col,fmt("%02d / %02d",have,count[i]),1);
    spots.push_back({24,y,432,42,i});
  }
  auto field=[&](int id,float y,const char *label,const char *name){
    ink.box(24,y,432,48,3,row==id?C(0x494435):C(0x28282d));
    ink.text(FN_CAPS,18,38,y+24,gray,label);
    ink.fit(FN_CAPS,23,282,y+24,white,name,249,0);
    for(int i=0;i<2;i++){
      ink.text(FN_STEN,25,i?432:135,y+24,yellow,i?">":"<",0);
      spots.push_back({i?282.f:24.f,y,i?174.f:258.f,48,id*2+i});
    }
  };
  const auto &item=styles[c][draft.style[c]];
  field(Style,325,"STYLE",item.name);
  Gate lock=lockedGear();
  if(!board){
    int dye=draft.color[c], logo=draft.logo[c];
    field(Color,381,"COLOR",dyes[dye]);
    field(Logo,490,"LOGO",brands[logo].name);
    for(int i=0;i<12;i++){
      float x=24+i*36;
      if(dye==i) ink.box(x,432,35,49,2,yellow);
      ink.box(x+3,436,29,41,2,C(colors[i]));
      spots.push_back({x,431,36,52,30+i});
    }
    for(int i=0;i<logos(c);i++){
      float x=24+54*i;
      if(!i) ink.text(FN_CAPS,16,x+26,565,white,"OFF",0);
      if(logo==i) ink.box(x,587,50,4,0,yellow);
      if(!(mask & (1u<<brands[i].gate))) ink.box(x,544,50,4,0,C(Ink::STOP));
      spots.push_back({x,540,54,54,50+i});
    }
    if(!(mask & (1u<<brands[logo].gate))) lock=brands[logo].gate;
  } else {
    ink.text(FN_STEN,42,32,440,white,item.name);
    ink.text(FN_TAPE,18,34,486,yellow,fmt("DECK NO. %02d  /  08",draft.style[4]+1));
  }
  if(!(mask & (1u<<item.gate))) lock=item.gate;
  ink.text(FN_CAPS,20,28,618,lock?yellow:gray,lock?std::string("LOCKED  /  ")+need[lock]:"READY TO WEAR");
  for(int i=0;i<4;i++){
    const char *actions[]={"ROTATE","RESET","CANCEL","APPLY"};
    float w=(ink.W-60)/4;
    button(18+i*(w+8),651,w,60+Rotate+i,actions[i],row==Rotate+i);
  }
}

// A small orthographic studio pass. No city draw, exposure history, clock or
// weather uniforms. Reuse the posed figure until the selection changes.
void studio(GLuint fb,int w,int h) {
  static Prog shader=makeProg("wardrobe",R"(
    layout(location=0) in vec3 p;
    layout(location=1) in vec4 normal;
    layout(location=2) in vec2 uv;
    layout(location=3) in vec4 col;
    layout(location=4) in vec4 mat;
    uniform mat4 view,projection;
    out vec3 tint,facing;
    out vec2 texcoord;
    out float bunch;
    flat out int signId,made;
    void main(){
      facing=mat3(view)*normal.xyz;
      tint=col.rgb;
      bunch=mat.y;
      signId=int(mat.x*255.+.5);
      made=int(mat.w*255.+.5);
      texcoord=uv;
      gl_Position=projection*view*vec4(p,1.);
    })",(std::string(R"(
    in vec3 tint,facing;
    in vec2 texcoord;
    in float bunch;
    flat in int signId,made;
    uniform sampler2DArray uAtlas;
    uniform sampler2D uNoise;
    out vec4 result;
)")+FABRIC_GLSL+R"(
    void main(){
      vec3 n=normalize(facing),toLight=normalize(vec3(-.5,.65,1.));
      if(n.z<0.) n=-n;
      vec3 c=tint;
      if(signId==11 && made>0){        // the same cloth as in the street, without its light
        vec3 a=pow(c,vec3(2.2)); float h,rough,sheen,wrap;
        fabric(made&15,texcoord,bunch,a,h,rough,sheen,wrap);
        c=pow(max(a*.95/(1.+.35*a.g),0.),vec3(.4545));
        c*=1.+clamp((dFdy(h)-dFdx(h))/max(length(fwidth(texcoord)),1e-5),-.5,.5)*.8;
        c+=sheen*.10*pow(1.-n.z,3.)+max(.55-rough,0.)*pow(max(dot(n,normalize(toLight+vec3(0.,0.,1.))),0.),24.);
      } else if(signId==18 && made>0) c*=1.+(texture(uNoise,texcoord*2.1).r-.5)*.12-max(1.-2.*bunch,0.)*.25;
      c*=.82+.25*dot(n,toLight);
      if(signId==6){
        vec4 t=texture(uAtlas,vec3(fract(texcoord.x),texcoord.y,floor(texcoord.x)));
        if(t.a<.35) discard;
        c*=pow(t.rgb,vec3(.4545));
      }
      result=vec4(c,1.);
    })").c_str(),"",false,false);
  Target &target = studioTarget;
  if(target.w!=w || target.h!=h) {
    R.freeTarget(target);
    target=R.makeTarget(w,h,GL_RGBA16F,true);
  }
  glBindFramebuffer(GL_FRAMEBUFFER,target.fb);
  glViewport(0,0,w,h);
  glDisable(GL_BLEND);
  glDisable(GL_CULL_FACE);
  glDisable(GL_SCISSOR_TEST);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glDepthFunc(GL_LEQUAL);
  glClearDepthf(1);
  glClearColor(.083f,.083f,.096f,1);
  glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  shader.use();
  R.tex(TU_ATLAS,GL_TEXTURE_2D_ARRAY,R.atlas);
  R.tex(TU_NOISE,GL_TEXTURE_2D,R.noise);
  auto render=[&](const GpuMesh &m,mat4 camera,mat4 projection) {
    shader.m("view",camera);
    shader.m("projection",projection);
    glBindVertexArray(m.vao);
    glDrawElements(GL_TRIANGLES,m.n,GL_UNSIGNED_INT,nullptr);
  };
  float width=720.f*w/h;
  int left=int(480.f*h/720);
  glViewport(left,h/9,w-left,h-h/9);
  glEnable(GL_SCISSOR_TEST);
  glScissor(left,h/9,w-left,h-h/9);
  glClearColor(.72f,.705f,.65f,1);
  glClear(GL_COLOR_BUFFER_BIT);
  glDisable(GL_SCISSOR_TEST);
  float aspect=(width-480)/640;
  if(category==4) {
    float a=turn+.26f*sinf(pageT*1.25f);
    vec3 center{0,.08f,0}, up{0,sinf(a),cosf(a)};
    float size=std::max(.25f,.46f/aspect);
    render(life.boardMesh[draft.style[4]],mLook(center+vec3{0,-cosf(a),sinf(a)},center,up),
           mOrtho(-size*aspect,size*aspect,-size,size,.01f,3));
  } else {
    static GpuMesh model,labels;
    static PlayerOutfit last;
    static int lastLabels=0;
    if(!model.n || memcmp(&draft,&last,sizeof draft)) {
      last=draft;
      Mesh mesh;
      MB b(&mesh);
      Look look=skaterLook(draft);
      drawPerson(b,solveBody(moveBody({},0,Move{},look,0)),look,0);
      model.upload(mesh,true);
    }
    const float height[]={1.21f,.54f,.115f,1.58f}, radius[]={.70f,.63f,.29f,.35f};
    float size=std::max(radius[category],.34f/aspect);
    vec3 at{0,height[category],0};
    render(model,mLook(at+yawDir(turn)+vec3{0,category==2?.20f:.035f,0},at,{0,1,0}),
           mOrtho(-aspect*size,aspect*size,-size,size,.01f,3));
    if(lastLabels!=Outfits::logos(category)) {
      lastLabels=Outfits::logos(category);
      Mesh mesh;
      MB b(&mesh);
      b.st=S(0xffffff,M_SIGN);
      for(int i=1;i<lastLabels;i++){
        float x=24+54*i;
        b.quadUV({x,583,0},{x+50,583,0},{x+50,551,0},{x,551,0},Outfits::badge[i]);
      }
      labels.upload(mesh,true);
    }
    glViewport(0,0,w,h);
    render(labels,mat4(),mOrtho(0,width,720,0,-1,1));
  }
  R.present(target.tex,fb,w,h);
}

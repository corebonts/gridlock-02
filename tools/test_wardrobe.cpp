// ./tools/run_game_test.sh tools/test_wardrobe.cpp --dev
#include "src/gridlock.cpp"
#define main gridlock_host_main
#include "linux/linux_main.cpp"
#undef main
#include <cassert>

static bool same(PlayerOutfit a, PlayerOutfit b) { return !memcmp(&a,&b,sizeof a); }

static void catalog() {
  using namespace Outfits;
  static_assert(SPOT_N==11 && HOME_N==8);
  assert(!strcmp(SPOTS[5].name,"PIER PRESSURE"));
  for (auto pair : {std::pair<int,Gate>{0,Party},{3,Zip},{5,Thunder},{8,Quarters},{11,Lot}}) {
    assert(earned(1u<<pair.first,0)==(1u|(1u<<pair.second)));
    missions.done=0;
    missions.beaten=0;
    gDash.big.clear();
    missions.begin(pair.first,false);
    missions.pass();
    assert(gDash.big.size()>=2 && gDash.big[0].a=="JOB DONE" && gDash.big[1].a=="WARDROBE UNLOCKED");
    gDash.big.clear();
    missions.outfitReward(earned(missions.done,0));
    assert(gDash.big.empty());
  }
  for(unsigned s=0;s<2048;s++) {
    int n=__builtin_popcount(s);
    unsigned expected=1 | ((n>=1)<<One) | ((n>=3)<<Three) | ((n>=6)<<Six) | ((n==11)<<All) | (!!(s&32)<<Pier);
    assert(earned(0,s)==expected);
  }
  missions.beaten=0;
  for(int i=0;i<11;i++) for(int repeat=0;repeat<2;repeat++) {
    gDash.big.clear();
    missions.cur=Missions::TRICKS;
    missions.cnt=i;
    missions.fresh=false;
    missions.num[1]=0;
    sk8.score=99999;
    missions.tricks(DT);
    assert(gDash.big[0].a=="SPOT CLEARED");
    bool reward=!repeat && (i==0 || i==2 || i==5 || i==10);
    assert((gDash.big.size()>1 && gDash.big[1].a=="WARDROBE UNLOCKED")==reward);
  }
  SaveData old,bad;
  assert(Saves::parse("jobs 0 3 5 8 11\nspots 0 1 2 3 4 5 6 7 8 9 10\nboards 0 3\nend\n",old));
  assert(same(old.outfit,{}) && earned(old.jobs,old.spots)==(1<<GateCount)-1);
  assert(Saves::parse("jobs\nspots\nboards 0 3\noutfit_styles 3 2 255 -4 7\noutfit_colors 42 nan 99 -1\noutfit_logos 3 4 5 6\nend\n",bad));
  assert(bad.freeroam.boardsMask==9 && bad.outfit.style[0]==0 && bad.outfit.style[4]==0 && bad.outfit.color[0]==11);
  for(auto id:bad.outfit.logo) assert(!id);
  for(int c=0;c<5;c++) for(int j=0;j<count[c];j++) {
    PlayerOutfit d;
    d.style[c]=j;
    assert(validate(d,1)==styles[c][j].gate);
  }
  old.outfit={{5,4,3,5,7},{0,11,2,7},{4,5,6,2}};
  SaveData reload;
  assert(Saves::parse(Saves::text(old),reload));
  saves.apply(reload);
  assert(same(player.look.outfit,old.outfit) && saves.take().freeroam.boardsMask==9);
  static Snap a,b,out;
  player.write(a);
  recd.push(a);
  saves.anew();
  assert(same(player.look.outfit,{}));
  player.write(b);
  recd.push(b);
  recd.sample(recd.count-1.8,out);
  assert(same(out.outfit,a.outfit));
  recd.sample(recd.count-1.2,out);
  assert(same(out.outfit,b.outfit));
  puts("PASS milestones, queues, saves and replay");
}

static void meshes() {
  Mesh mesh;
  MB b(&mesh);
  auto test=[&](Skel sk,const Look &l) {
    mesh.clear();
    drawPerson(b,sk,l,0);
    assert(!mesh.i.empty());
    for(const auto &v:mesh.v) assert(std::isfinite(len(v.p)) && std::isfinite(len(v.n)));
    for(auto i:mesh.i) assert(i<mesh.v.size());
  };
  int index=0;
  for(int t=0;t<6;t++) for(int p=0;p<5;p++) for(int s=0;s<5;s++) for(int h=0;h<6;h++){
    PlayerOutfit o;
    o.style[0]=t; o.style[1]=p; o.style[2]=s; o.style[3]=h;
    for(int k=0;k<4;k++){
      o.logo[k]=(index+k)%Outfits::logos(k);
      o.color[k]=(index+k)%12;
    }
    index++;
    Look l=skaterLook(o);
    Move m;
    m.crouch=1;
    test(solveBody(moveBody({},0,m,l,0)),l);
    Pose pose=restPose();
    pose[P_GRAB]=1;
    pose[P_CROUCH]=.68f;
    test(skaterSkel(pose,{},qaxis({1,0,0},.8f),{0,1,0},{1,0,0},{.1f,0,0}),l);
    VehS v;
    v.kind=VK_CAB;
    test(carSkel(v,l,.4f,0),l);
    v.kind=VK_BMX;
    test(riderSkel(v,l,.35f),l);
    test(clipSkel({},0,CL_FALLEN,.2f,l),l);
  }
  for(auto &deck:life.boardMesh) assert(deck.n && deck.n==life.boardMesh[0].n);
  puts("PASS 900 clothing combinations in five poses and eight deck meshes");
}

static void properties() {
  saves.apply(SaveData{});
  Input in{};
  auto use=[](int i){gKeys.act=true; homes.useHome(i);};
  hero.cash=0;
  use(1);
  assert(homes.offer<0);
  hero.cash=200000;
  for(int i=0;i<HOME_N;i++) {
    hero.heat=1;
    use(i);
    assert(homes.menuHome<0 && homes.offer<0);
    hero.heat=0;
    if(i) {
      auto cash=hero.cash;
      use(i);
      assert(homes.offer==i && !homes.owns(i));
      use(i);
      assert(homes.owns(i) && hero.cash==cash-HOMES[i].price);
    }
    use(i);
    game.menu(DT);
    assert(game.mode==Game::PAUSE && front.page==Front::RESIDENCE && front.residence==i);
    auto hour=gEnv.hour;
    assert(front.propertyInput(in,0,0,false,false,1)==Front::RESUME);
    places.dipDo();
    places.dipT=-1;
    assert(homes.lastHome==i && gEnv.hour==fmodf(hour+6,24.f));
    game.mode=Game::PLAY;
  }
  front.openResidence(0);
  assert(front.propertyInput(in,0,0,false,false,2)==Front::RESUME && missions.delivered.i<0);
  missions.park(VK_CAB,0xffbb11);
  assert(front.propertyInput(in,0,0,false,false,2)==Front::RESUME && missions.delivered.i>=0);
  use(0);
  game.menu(DT);
  game.in.hit[K_OK]=true;
  game.menu(DT);
  assert(front.page==Front::OUTFIT);
  auto time=gTime, rain=gEnv.rain;
  front.sky=2;
  game.frame(.05f,0,1280,720,1);
  assert(time==gTime && rain==gEnv.rain);
  auto click=[&](int id){return front.propertyInput(in,0,0,false,false,id);};
  click(36); click(52); click(11);
  assert(front.draft.color[0]==6 && front.draft.logo[0]==2 && front.draft.style[0]==1);
  click(11);
  assert(click(60+Front::Apply)==Front::NOTHING && same(player.look.outfit,{}));
  click(60+Front::Reset);
  assert(same(front.draft,{}));
  click(11);
  assert(click(60+Front::Cancel)==Front::RESUME && same(player.look.outfit,{}));
  front.openWardrobe();
  click(11);
  char temp[]="/tmp/gridlock-wardrobe-XXXXXX";
  assert(mkdtemp(temp));
  saves.open(temp);
  saves.start(true);
  game.frame(DT,0,1280,720,1);
  front.point(.88f,.94f);
  front.click=true;
  game.menu(DT);
  assert(game.mode==Game::PLAY && !front.studioTarget.fb && player.look.outfit.style[0]==1);
  saves.quit();
  Saves file;
  file.open(temp);
  assert(file.held.outfit.style[0]==1);
  unlink((std::string(temp)+"/save.txt").c_str());
  assert(!rmdir(temp));
  puts("PASS eight residences, police, purchase, sleep, garage, pause and wardrobe actions");
}
int main() {
  setbuf(stdout,nullptr);
  gStory=false;
  gLinuxNoAudio=true;
  linux_host::initLinuxFonts("");
  linux_host::HeadlessEgl egl;
  assert(egl.init(1280,720));
  gGlesCaps.init();
  game.init();
  game.mode=Game::PLAY;
  front.title=false;
  catalog();
  properties();
  meshes();
  W.shut();
  egl.shutdown();
  return 0;
}

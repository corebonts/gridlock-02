// Screen prints, in sign-atlas pixels, y up. Deck trucks span x=128..178 and 462..512.
namespace Outfits {
constexpr unsigned inkBlack=0x171820, paper=0xffefd0, gold=0xffbb29, wine=0x802137, aqua=0x41bdbb;

static void pigeon(Paint &p,float x,float y) {
  for (float s : {-1.f,1.f}) {
    for (int i=0;i<5;i++) {
      float tip=x+s*(126-i*12), h=y+62-i*23;
      p.poly(i%2 ? 0xb0bdc4 : paper,{{x,y},{tip,h},{tip-s*12,h-21},{x,y-32}});
    }
  }
  p.disc(inkBlack,x,y-5,33,45);
  p.disc(aqua,x,y+12,26,27);
  p.disc(0x858897,x+5,y+29,24);
  p.poly(gold,{{x+21,y+35},{x+49,y+26},{x+21,y+21}});
  p.disc(inkBlack,x+14,y+34,5);
  p.disc(paper,x+15,y+35,2);
  p.disc(gold,x+4,y+59,32,6);
  p.disc(wine,x+4,y+59,25,3);
}
static void television(Paint &p,float x,float y) {
  for (float s : {-1.f,1.f}) p.line(paper,x,y+36,x+s*49,y+73,4);
  p.fill(paper,x-86,y-49,172,96);
  p.fill(inkBlack,x-81,y-44,162,86);
  unsigned bars[]={0xedeccd,gold,aqua,0xbf638b,0x535fac};
  for(int j=0;j<5;j++) p.fill(bars[j],x-74+26*j,y-36,26,71);
  for(int j=0;j<19;j++) p.fill(j%2?paper:inkBlack,x-74+j*71%80,y-34+j*3,45,2,.75f);
  for(float h : {-15.f,12.f}) p.disc(paper,x+68,y+h,7);
  p.poly(inkBlack,{{x-29,y+36},{x,y+3},{x-14,y-3},{x+9,y-36},{x-4,y-4},{x+11,y+1}});
}
static void routes(Paint &p,float x,float y,float r) {
  unsigned colors[]={0xc94529,0x18835c,0x2764a4};
  for(int i=0;i<3;i++) {
    float a=x+(i-1)*r*2.2f;
    p.disc(colors[i],a,y,r);
    p.text(i==0?"3":i==1?"R":"L",F_IMPACT,r*1.65f,a,y,paper);
  }
}
static void paintGear() {
  deck[0]=badge[7]=Kit::tBoard;
  for(int i=1;i<=6;i++) badge[i]=gAtlas.add(288,184,[i](Paint &p){
    p.all(i==4?wine:inkBlack);
    p.frame(paper,5,3);
    switch(i) {
    case 1:
      p.text("CURB",F_IMPACT,110,144,123,gold,250);
      p.text("U N I O N",F_IMPACT,76,144,48,paper,252);
      p.poly(inkBlack,{{155,184},{133,107},{150,92},{119,0},{164,94},{144,111}});
      p.line(inkBlack,147,94,188,112,5);
      break;
    case 2:
      for(int j=0;j<3;j++) {
        float y=20+j*48;
        p.line(gold,18,y,106,y,5);
        p.line(gold,25,y,94,y+46,6);
        for(int k=0;k<8;k++) p.fill(gold,20+11*k,y,3,18);
      }
      p.text("NINE",F_IMPACT,75,193,125,paper,144);
      p.text("FLIGHTS",F_IMPACT,68,193,59,paper,144);
      break;
    case 3:
      p.poly(gold,{{63,160},{225,160},{213,68},{144,12},{75,68}});
      p.text("BA",F_COPPER,106,144,117,wine,150,0,paper,5);
      p.text("ATHLETIC",F_IMPACT,33,144,61,paper,172,0,wine,6);
      break;
    case 4:
      pigeon(p,144,101);
      p.text("GUTTER SAINT",F_IMPACT,37,144,32,paper,242);
      break;
    case 5:
      television(p,144,98);
      p.text("DEAD AIR",F_IMPACT,39,144,29,paper,248);
      break;
    case 6:
      routes(p,144,123,36);
      p.text("THIRD RAIL",F_IMPACT,56,144,47,paper,248);
    }
  });
  for(int i=1;i<8;i++) deck[i]=gAtlas.add(640,164,[i](Paint &p){
    p.all(inkBlack);
    switch(i) {
    case 1:
      for(int j=0;j<3;j++) {
        float y=25+26*j;
        unsigned c=j==0?gold:j==1?aqua:0xdf4927;
        p.line(c,0,y,140,y,11);
        p.line(c,140,y,254,y+60,11);
        p.line(c,254,y+60,640,y+60,11);
      }
      p.fill(inkBlack,207,15,226,137);
      p.text("Third Rail",F_HELV,65,320,115,paper,212);
      routes(p,320,51,29);
      break;
    case 2:
      p.all(wine);
      for(int j=0;j<24;j++) {
        float a=j*TAU/24;
        p.line(0xa63643,320,79,320+350*cosf(a),79+350*sinf(a),9);
      }
      for(float x : {77.f,563.f}) p.ring(gold,x,82,42,6);
      pigeon(p,320,93);
      p.text("GUTTER SAINT",F_IMPACT,37,320,23,paper,225,0,inkBlack,4);
      break;
    case 3:
      for(int j=0;j<48;j++) p.disc(0x99b82b,j*71%640,j*37%164,3+j%7);
      p.line(paper,76,60,205,20,7);
      p.line(paper,205,20,310,47,7);
      p.disc(0x90929e,304,58,77,46);
      p.poly(0xbebec6,{{310,38},{338,115},{442,55}});
      p.disc(inkBlack,364,79,9);
      p.disc(wine,438,56,10);
      p.disc(0xdb8580,322,89,21);
      p.poly(gold,{{326,106},{312,152},{343,129},{355,159},{369,127},{395,149},{379,101}});
      for(int j=-1;j<=1;j++) p.line(paper,410,58,458,57+16*j,3);
      p.text("RAT",F_IMPACT,61,263,128,paper,94,0,inkBlack,6);
      p.text("PATROL",F_IMPACT,48,360,27,gold,158,0,inkBlack,5);
      break;
    case 4:
      p.all(0xed8145);
      p.disc(gold,320,94,86);
      for(float x : {64.f,226.f,530.f}) {
        p.line(inkBlack,x,35,x,136,10);
        p.line(inkBlack,x-46,103,x+101,121,9);
        p.line(inkBlack,x,136,x+101,121,4);
        p.line(inkBlack,x+87,119,x+87,64,3);
        p.fill(inkBlack,x+69,58,36,13);
      }
      p.fill(0x164264,0,0,640,45);
      for(int j=0;j<18;j++){
        float x=j*40;
        p.disc(paper,x,38,33,24);
        p.disc(aqua,x+4,32,31,21);
        p.disc(0x164264,x+12,24,28,21);
      }
      p.text("PIER PRESSURE",F_IMPACT,55,320,73,paper,242,0,inkBlack,8);
      break;
    case 5:
      p.all(0xc92924);
      p.poly(paper,{{0,22},{0,54},{640,147},{640,115}});
      for(int j=0;j<45;j++) p.ring(paper,j*71%640,j*37%164,3+j%6,2);
      p.disc(wine,320,82,126,79);
      p.text("ZIP",F_IMPACT,115,320,106,paper,190,0,inkBlack,5);
      p.text("C O L A",F_COPPER,41,320,38,gold,160);
      break;
    case 6:
      for(int j=0;j<75;j++) p.fill(j%3==0?0xc36895:paper,j*71%640,j*37%164,17+j%45,3+j%14,.55f);
      p.poly(inkBlack,{{172,164},{452,164},{422,75},{463,0},{191,0},{230,76}});
      television(p,320,91);
      p.text("DEAD AIR",F_IMPACT,46,320,25,paper,218);
      break;
    case 7:
      p.all(0x863824);
      for(int j=0;j<9;j++) for(int k=-1;k<18;k++) p.fill(0xc86141,k*39+19*(j%2),j*20,36,17);
      for(int j=0;j<24;j++){
        int h=42+j*37%110;
        p.fill(inkBlack,j*28,0,27,h);
        for(int k=8;k<h;k+=14) p.fill(gold,j*28+6,k,8,7);
      }
      p.fill(aqua,211,12,218,87);
      p.fill(inkBlack,283,31,74,45);
      for(float x : {251.f,389.f}) { p.disc(inkBlack,x,54,34); p.ring(paper,x,54,25,3); p.disc(gold,x,54,11); }
      p.text("BLOCK PARTY",F_IMPACT,58,320,130,gold,250,0,inkBlack,7);
      break;
    }
    for(int k=0;k<270;k++) p.fill(paper,k*137%640,k*k*43%163,2+k%8,1,.29f);
  });
}
}

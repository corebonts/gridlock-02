#pragma once

// IDs are indices in these append-only tables. NYC is Dex's original back print.
struct PlayerOutfit {
  uint8_t style[5] = {0,0,0,1,0}, color[4] = {11,4,0,10}, logo[4] = {7,0,0,0};
};
static_assert(sizeof(PlayerOutfit) == 13);

namespace Outfits {
enum Gate { Free, Party, One, Three, Six, All, Thunder, Quarters, Lot, Pier, Zip, GateCount };
inline constexpr const char *need[] = {"", "Complete Block Party", "Clear 1 skate spot", "Clear 3 skate spots",
  "Clear 6 skate spots", "Clear all 11 skate spots", "Complete Thunder Avenue 3", "Complete Nine Tons of Quarters",
  "Complete The Lot", "Clear Pier Pressure", "Complete Zip Zip"};
inline unsigned earned(unsigned jobs, unsigned spots) {
  int n = __builtin_popcount(spots & 2047);
  unsigned mask = 1;
  auto grant = [&](Gate g, bool yes) { if (yes) mask |= 1u << g; };
  grant(Party, jobs & 1);
  grant(One, n >= 1);
  grant(Three, n >= 3);
  grant(Six, n >= 6);
  grant(All, n == 11);
  grant(Thunder, jobs & (1<<5));
  grant(Quarters, jobs & (1<<8));
  grant(Lot, jobs & (1<<11));
  grant(Pier, spots & (1<<5));
  grant(Zip, jobs & (1<<3));
  return mask;
}
struct Item { const char *name; Gate gate = Free; };
inline constexpr Item styles[5][8] = {
  {{"Layered graphic tee"},{"Oversized tee"},{"Pullover hoodie",Party},{"Varsity jacket",Lot},{"Striped track jacket",Six},{"Quilted puffer",Lot}},
  {{"Baggy denim"},{"Straight jeans"},{"Cargo pants",Three},{"Track pants",Six},{"Long skate shorts",One}},
  {{"Chunky skate shoes"},{"Canvas low-tops"},{"High-tops",Three},{"Retro runners",Thunder},{"Work boots",Quarters}},
  {{"No hat"},{"Knit beanie"},{"Forward cap"},{"Backwards cap",Party},{"Bucket hat",Quarters},{"Cuffed beanie",All}},
  {{"Meter Drop"},{"Third Rail",One},{"Gutter Saint",Three},{"Rat Patrol",Six},{"Pier Pressure",Pier},{"Zip Cola",Zip},{"Dead Air",Thunder},{"Block Party",All}}
};
inline constexpr Item brands[] = {{"Unbranded"},{"Curb Union"},{"Nine Flights"},{"Backlot Athletic",Party},
  {"Gutter Saint",Three},{"Dead Air",Thunder},{"Third Rail",One},{"NYC Classic"}};
inline constexpr int count[] = {6,5,5,6,8};
inline constexpr int logos(int i) { return i ? 7 : 8; }
inline constexpr unsigned colors[] = {0x26262b,0x47474a,0xe3d5b9,0xf6f5f0,0x33456a,0x7794ad,0x1d2b44,0x21533c,0x747643,0xda9924,0x882636,0x155663};
inline constexpr const char *dyes[] = {"Washed black","Charcoal","Cream","White","Indigo","Faded denim","Navy","Forest green","Olive","Mustard","Burgundy","Teal"};
inline constexpr unsigned wheels[] = {0xf2efe6,0xf59925,0xeecf92,0xb6cb43,0x69cad3,0xdd3429,0xce7dba,0xf8c33e};
inline vec4 badge[8], deck[8];
inline Gate validate(PlayerOutfit &o, unsigned mask) {
  PlayerOutfit base;
  Gate locked = Free;
  auto check = [&](uint8_t &v, int max, const Item *items, int fallback) {
    if (v >= max) v = fallback;
    if (!(mask & (1u << items[v].gate))) {
      locked = items[v].gate;
      v = fallback;
    }
  };
  for (int i=0; i<5; ++i) {
    check(o.style[i],count[i],styles[i],base.style[i]);
    if (i==4) break;
    if (o.color[i]>=12) o.color[i]=base.color[i];
    check(o.logo[i],logos(i),brands,0);
  }
  return locked;
}
}

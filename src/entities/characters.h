#pragma once
#include "core/core.h"

// ============================================================================
//  6. CHARACTERS
//     Public types, constants, pose clips and function prototypes.
//     Heavy procedural mesh lofting lives in src/entities/characters.cpp.
// ============================================================================

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip
struct Skel {
  vec3 j[J_N];
};
inline constexpr float THIGH = .43f, SHIN = .42f, UARM = .28f, FARM = .27f, ANKLE = .082f;
inline constexpr float DECK_Y = .105f, BOARD_HALF = .405f;

#include "outfit.h"
struct Look {
  PlayerOutfit outfit;
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0;
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, glasses = false, phones = false, capBack = false, hero = false;
  int face = 0, cut = 0, specs = 0;  // face: one of eight shapes of either sex, or enum FaceId; cut: a variation on hairT; specs: enum Specs, if he wears glasses
  float age = .3f;                   // 0 twenty, .5 in the forties, 1 past seventy
  vec3 eye{.33f, .20f, .11f};        // iris
  // What faceOf adds to a finished look without a change to what it holds: shoulders and hips from slight (-1) to broad (1), stomach on top of belly, how far the hair
  // has gone grey, how much of a bright colour is left (1 all of it), and the skin's own shade. None of it counts for Dex.
  float broad = 0, seat = 0, paunch = 0, grey = 0, calm = 1;
  vec3 tone{1, 1, 1};
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
inline float headScale(const Look &L) { return L.fem ? .885f : .925f; }  // of the templates for heads, hair and hats
enum FaceId { FC_DEX = 8, FC_MINA, FC_MURRAY, FC_LORRAINE, FC_MO, FC_VIC, FC_CHIP, FC_LOTT, FC_BEA, FC_DOT, FC_FAY, FC_RUTH, FC_GUS, FC_END };  // Look::face, people with a face of their own
enum Specs { SP_WIRE, SP_ROUND, SP_PLASTIC, SP_LARGE, SP_SUN, SP_AVIATOR, SP_N };  // Look::specs: thin metal, round metal, dark plastic, big old frames; the last two are sunglasses
enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass
    // buttons, waist pouch, shoulder patches, collar and tie

struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1, shrug = 0;  // shrug: how far the shoulders have risen, m
};

enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};

struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0, steady = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off; steady: 1 keeps his weight where it is, as
    // when aiming
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.

enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };

enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};
struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze
struct Clip {
  const PoseKey *k;
  int n;
  float len() const { return k[n - 1].v[0]; }
};

inline constexpr int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};

extern const Clip CL_JAB, CL_CROSS, CL_HOOK, CL_KICK, CL_BAT,
                  CL_LAND, CL_ROLL, CL_UPBACK, CL_UPFRONT, CL_CLIMB,
                  CL_VAULT, CL_COWER, CL_HANDSUP, CL_FALLEN,
                  CL_STRETCH, CL_WATCH, CL_SHAKE;

vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole);
vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q);
Skel solveBody(BodyIn b);
struct Cloths {
  uint8_t top, slv, legs, hat, bag, shoe;
};  // what each piece is made of, enum Fabric
Cloths clothsOf(const Look &L);
int lodFor(float dist);
// What a face does, all 0 at rest. The closest and the near level show all of it, the middle one only whether the eyes are shut.
struct Expr {
  float blink = 0, lids = 0;  // 1 shut; -1 wide open .. 1 narrowed
  float yaw = 0, pitch = 0;   // the way the eyes have turned from straight ahead, radians to his right and up
  float jaw = 0, lips = 0;    // 1 wide open; -1 rounded .. 1 drawn wide
  float brow = 0, knit = 0;   // -1 lowered .. 1 raised; their inner ends: -1 pushed up (worry) .. 1 drawn down and together (anger)
  float smile = 0;            // corners of the mouth, -1 down .. 1 up
};
inline constexpr float EYE_YAW = .42f, EYE_UP = .24f, EYE_DOWN = .30f;  // how far the eyes turn
void drawPerson(MB &m, const Skel &s, const Look &L, int lod, const Expr &e = {});  // lod -1 closest, 0 near, 1 middle, 2 far, 3 a long way off
// All of these depend on their arguments alone, so a replay shows the same face. t: Snap::t, id: whose face it is.
float roll(int id, int k, int salt);                     // 0 .. 1, the same for the same three numbers
float blinkAt(float t, int id);                          // 0 open .. 1 shut
bool eyesTo(const Skel &s, vec3 at, vec2 &a);            // how the eyes have to turn to see a point, right and up; false if it lies too far round
void gazeAt(Expr &e, float t, int id, const vec2 *to, float share);  // eyes that rest and jump; to: whom he looks at, for that share of the time
void sayLine(Expr &e, const char *text, float t, float dur, float loud = 1);  // the mouth t seconds into a line that takes dur to say
void chatter(Expr &e, float t, int id, float loud = 1);  // somebody who talks, nobody knows about what
void buildBoard(MB &m, vec4 graphic, int deck = 0);
// Who gets the closest level besides Dex: whoever of the cast he talks to, and the two people nearest to the camera. Everybody who is drawn asks for it with
// lod(); who gets it is settled between two frames, and whoever has it keeps it until he is clearly farther off than the next one. The finest heads are made
// when first needed, one part a frame, and until they are there their owners stay at the level they had.
struct CloseUps {
  static constexpr int CROWD = 2, CAST = 2, MOST = 3, KEPT = 8;  // of the crowd, of the cast, altogether; finest heads kept in memory
  static constexpr float NEAR_ = 4.f, FAR_ = 5.f, EDGE = .8f, TALK = 7.f;
  struct One {
    int key;
    float d;
    bool talks;
    int gone;  // frames since he was last drawn
  };
  One on[MOST], asked[24];
  int n = 0, m = 0;
  uint32_t now = 0, made = 0;  // frames so far, and the last one in which a part was made
  void frame(bool off);        // before anybody is drawn; off: nobody but Dex, as in replays
  int lod(int key, const Look &l, float d, bool talks, int lod);
};
extern CloseUps gClose;
int closeHeads();             // how many of the finest heads there are
bool closeHead(const Look &l);  // whether his is among them
Pose restPose();
float deckRise(float x);
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt);
float strideOf(float v);
vec3 shoulderAt(const BodyIn &b, int q);
BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm, int id = 0);  // id: whose way of moving it is; Dex has one of his own
Skel sized(Skel k, vec3 p, float s);
struct Manner {
  float t = -1;      // Snap::t; below 0: now
  float cycle = 0;   // metres his phase takes for one cycle, 0: as for the crowd, whose phase runs 4.75 rad for every metre at scale 1
  float gaze = 0;    // the way the head is turned, NpcS::gaze: the shoulders follow a little
  float heed = 0;    // 1 has somebody to attend to and does not look about
  float busy = 0;    // 1 his hands have something to do
};  // what walkSkel has to know besides where and who he is
Skel walkSkelImpl(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed, float seatGroundY, const Manner &how = {});
float paceOf(const Look &L);                        // how fast somebody of his age and build walks, 1 on average
inline bool loaded(const Look &L) { return L.bag == 2 || L.bag == 3; }  // a shopping bag or a briefcase in his right hand
void hangLoad(BodyIn &b, vec3 F, const Look &L);    // whatever the rest of him does, that arm stays down. F: the way he faces
Look citizenLook(Rng &r);
Look roleLook(int role, Rng &r);
Look randomLook(Rng &r);
Look skaterLook(PlayerOutfit outfit = {});
void faceOf(Look &l);  // gives a finished look a face, an age and eyes that depend on nothing but the look itself
PoseKey keyAt(const Clip &c, float t);
PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t);
BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0);
Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0);
void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0});
void gripAlong(BodyIn &b, int q, vec3 t);
void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick, bool rifle = false);
// A golfer, right-handed: the ball lies straight ahead of him and flies to his left.
enum ClubKind { CLUB_WOOD, CLUB_IRON, CLUB_PUTTER, CLUB_KINDS };
static constexpr float CLUB_BALL[CLUB_KINDS] = {.80f, .66f, .46f};  // from his feet to the ball, for somebody of scale 1
// s: 0 standing over the ball .. 1 the top of the backswing .. 2 the ball is hit .. 3 the end; size: how far back he goes, 1 for a full swing.
// shaft: which way the club points from his hands.
BodyIn golfBody(vec3 p, float yaw, ClubKind club, float s, float size, const Look &L, vec3 &shaft);
Skel blendSkel(const Skel &a, const Skel &b, float t);
Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1);
inline mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

#ifndef CHAR_NO_WORLD
inline Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed, const Manner &how = {}) {
  float gy = -1e9f;
  if (sit) {
    vec3 F = yawDir(yaw);
    gy = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f).y;
  }
  return walkSkelImpl(p, yaw, phase, speed, react, cheer, sit, L, seed, gy, how);
}
#endif

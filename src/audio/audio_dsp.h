#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "core/math.inl"
#if defined(__ANDROID__)
#include "android/jni/compat_audio.h"
#elif defined(__linux__)
#include "linux/compat_audio.h"
#endif

// ============================================================================
//  8. AUDIO DSP — declarations shared between audio_dsp.cpp and audio.inl
// ============================================================================

static constexpr int AUDIO_VK_N = 16;  // the built-in kinds, then an electric cart
static constexpr int AUDIO_NOISES_VOX = 10, AUDIO_SCREAMS = 4, AUDIO_OWS = 5;  // per kind of voice: low ones first, then as many high ones
static constexpr int AUDIO_CHEERS = 4, AUDIO_OOHS = 3, AUDIO_TALKERS = 4;

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  SX_CREAK,
  SX_COLLAPSE,
  SX_CANOPY,
  SX_OW,
  SX_RIFLE,
  SX_TRAIN_DOOR,
  SX_TRAIN_CHIME,
  SX_TRAIN_HORN,
  SX_GOLF_DRIVE,
  SX_GOLF_IRON,
  SX_GOLF_PUTT,
  SX_GOLF_SAND,
  SX_GOLF_CUP,
  SX_APPLAUSE,
  SX_N
};

struct Svf {  // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100) {
    float g = tanf(PI * std::min(f, sr * .45f) / sr);
    k = 1 / q;
    a1 = 1 / (1 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
    return *this;
  }
  float bp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return v1 * k;
  }
  float lp(float x) {
    bp(x);
    return s2;
  }
  float hp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return x - k * v1 - v2;
  }
};
struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345) : s(q) {}
  float operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (int32_t)s * 4.6566e-10f;
  }
};
// A noise the physics reports in knocks, a few a second, kept up as one: it rises quickly, holds until the next knock is overdue and then dies away.
struct SkidHold {
  float v = 0, want = 0, hold = 0, keep = .34f, fade = 8;
  void feed(float x) {
    want = hold > 0 ? want + (x - want) * .5f : x;
    hold = keep;
  }
  void tick(float dt) {
    hold -= dt;
    const float t = hold > 0 ? want : 0;
    v += (t - v) * (1 - expf(-(t > v ? 24 : fade) * dt));
    if (v < 1e-3f && t == 0) v = 0;
  }
};
float sfxReach(int s);  // how far a one-shot carries, in metres to half its loudness

static float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns
typedef std::vector<float> Wave;


struct MotorSpec {
  int cyl;
  float at[8];
  int bank;
  float uneven, idle, red;  // at: when each cylinder fires, 0..1 over two turns. bank: bit set = second exhaust pipe. uneven: how much the cylinders differ
  float pipe, back, shut, open, silOff, silOn;  // pipe: length in milliseconds there and back, and how much returns. shut, open: corner of the pulse in Hz off
                                                // and on the throttle. sil: corner of the silencer
  float body, bodyG, intake, intakeG, knock, knockF, whine, teeth, lope, rasp,
      gain;  // resonance of the box, roar of the air filter, rattle and its pitch, gear whine and its order, wandering idle, distortion
  float damp = .30f;  // how much treble survives each trip through the pipe
};
extern const MotorSpec MOTOR[AUDIO_VK_N];

// A lorry's air horn: a steel diaphragm slapping on the mouth of a trumpet. Air has to build up first, so the note starts flat and climbs into place.
struct AirHorn {
  float ph = 0, press = 0;
  Svf a, b, c;
  void bell(float dop) { a.set(640 * dop, .9f), b.set(1650 * dop, 1.4f), c.set(3300 * dop, 1.3f); }
  float tick(float f, float push, float rise, float n) {
    press += (push - press) * rise;
    ph += f * (.88f + .12f * std::min(1.f, press * 1.15f)) * (1 + .012f * n) / 44100;
    if (ph >= 1) ph -= 1;
    const float flow = ph < .26f ? ph / .26f : ph < .31f ? 1 - (ph - .26f) / .05f : 0, x = (flow - .155f) + n * .30f * flow;  // opens slowly, slams shut
    return tanhf(1.9f * (a.bp(x) * .9f + b.bp(x) * 1.9f + c.bp(x) * 1.9f + x * .10f)) * press;
  }
};

struct Motor {
  enum { CAP = 1024 };
  float ph = 0, carry[2] = {}, p1[2] = {}, p2[2] = {}, ret[2] = {}, line[2][CAP] = {}, tilt[8] = {}, env = 0, kn = 0, s1 = 0, s2 = 0, dc = 0, walk = 0, wob = 0;
  int w = 0, k = 0;
  float jit = 0, puffs = 0;
  Svf box, air, tap, shell, chuff;
  Hiss nz{4711};
  void reset(uint32_t seed);
  void run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop);
};

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0, spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  int aircraft = 0;  // 1 trainer, 2 sport, 3 turbine, 4 helicopter: silent here, see Scene::rotor
  int boat = 0;      // 1 jetski, 2 outboard, 3 sailboat, 4 rowboat
};  // key: which vehicle, 0 = none. soft: wheels on grass or earth, deck: on the steel of the bridge. dull: 0 clear .. 1 behind walls
// One vehicle as heard. Everything is smoothed here, since news arrives once a picture and the ear hears every step.
struct Ride {
  RideIn in;
  uint32_t key = 0;
  Motor motor;
  Svf t1, t2, wd, sk, sn, hf, sc[3], tw;
  Hiss nz{9};
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, gain = 0, pan = 0, dop = 1, dull = 0, run = 0, hornE = 0, hornT = 0, boost = 0, whis = 0,
         hp[4] = {}, beepT = 0, beepP = 0, tick = 0, tock = 0, seam = 0, chain = 0, lp1 = 0, lp2 = 0, popT = 0, wasLoad = 0, grain = 0,
        soft = 0, deck = 0, spray = 0, last = 0, held = 0;
  struct Tread {  // one tyre letting go and gripping again, hundreds of times a second and never twice alike
    float ph = 0, inc = 0, amp = 0, sharp = 0, bite = .5f, biteTo = .5f, lean = 0, t = 0;
  } tread[3];
  Svf rub, crn[2], panel[6], grit, cav, sprayF;
  Svf hub[3], chainF[2], rubber[2], jingle, jingle2;
  float slap = 0, slapA = 0, slapT = .5f, push = 0, clickJ = 0, links = 0, legs = 0, bump = 0;
  int tooth = 0, slaps = 0;
  AirHorn trumpet[2];
  float rag = 1, ragTo = 1, ragT = 0;
  float roll[2] = {}, hum = 0, humJ = 0, patch = 1, patchTo = 1, patchT = 6, axleT = 0, thump = 0, buff = 1, buffTo = 1, buffT = 0;
  int axle = 0;
  struct Shriek {  // steel on steel, singing for a moment
    float ph = 0, f = 1200, a = 0, to = 0, t = 0, wob = 0, slide = 0;
  } shriek[3];
  float wander = 0, popT2 = 0, grate = .5f, drag = .5f, rasp = 0, chat_ = 0, cry = 0, lump = 0, held2 = 0, bite = .8f, biteTo = .8f, biteT = 0, bite1 = 0, gritty = 0, weight = 0;
  int pops = 0;
  bool stopped = true;
  struct Cue {
    int sfx;
    float vol, pitch;
  };  // one-shots it wants played: shifts, backfires, air brakes
  // Renders n samples into o (mono, before distance) and returns whether anything sounded.
  bool run_(float *o, int n, void (*cue)(void *, const Cue &), void *ctx);
};

// ---- sirens ------------------------------------------------------------------
struct SirenIn {
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  bool near = false;
};  // near: the driver is close to somebody and switches from the slow wail to the yelp
struct Siren {
  SirenIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0, t = 0, ph = 0, mixN = 0, hold = 0, blip = 0, lp1 = 0;
  Svf a, b;
  bool yelp = false;
  Hiss nz{77};
  bool run(float *o, int n);
};

// ---- trains ------------------------------------------------------------------
struct TrainIn {
  uint32_t key = 0;
  float speed = 0, power = 0, gain = 0, pan = 0, dop = 1, dull = 0;
  bool aboard = false;
};  // power: 1 pulls away .. -1 brakes. aboard: heard from within, where the floor carries the sound
struct TrainVoice {
  TrainIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dull = 0, speed = 0, power = 0, aboard = 0, way = 0, mesh = 0, mJit = 0, hum = 0, brown = 0, lp1 = 0, lp2 = 0, sway[3] = {1, 1, 1},
        swayTo[3] = {1, 1, 1}, swayT[3] = {}, push = 0, pushA = 0, ring = 0;
  Svf low, mid, roar, rail, gear, fan, thud, knock_, steel_[2];
  Ride::Shriek cry[3];
  float bite = 0;
  Hiss nz{1904};
  bool run(float *o, int n);
};

enum Station { ST_OFF, ST_CRATE, ST_MIRROR, ST_GUTTER, ST_CANDELA, ST_BLUE, ST_CHATTER, ST_TAPE, ST_N };
extern const char *ST_NAME[ST_N];
extern const char *ST_STYLE[ST_N];

struct Band;

struct Radio {
  enum { BLK = 1024, QN = 160 };
  struct Blk {
    int serial, n;
    float s[BLK * 2];
  };
  std::unique_ptr<Blk[]> q{new Blk[QN]};
  std::atomic<uint32_t> head{0}, tail{0};
  std::atomic<int> want{0};
  std::atomic<bool> quit{false};
  std::atomic<double> clock{0};
  std::thread th;
  bool live = false;
  bool first = true;
  double boot = 0;  // want: station in the low byte, a serial number above it
  std::unique_ptr<Band> band;
  int have = 0, v = 0, b = 0;
  std::vector<float> bar;
  size_t at = 0;
  double spent = 0;
  int pos = 0;
  float c[2] = {}, p[2] = {}, fr = 0, on = 0;
  bool dry = true;

  Radio();
  ~Radio();
  bool pump();
  void start(double t0);
  void stop();
  bool fetch();
  void read(float *l, float *r, int n, float step);
};

// ---- everything the ear needs to know ----------------------------------------
// Filled once a picture from the Snap on screen (45g_ears) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0, steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0, subway = 0,
        crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 1, crowd = 0, birds = 0, pigeons = 0, gulls = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1;
  RideIn ride[7];
  SirenIn siren[3];
  TrainIn train[2];
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0;  // the police helicopter: loudness, side, doppler, 1 when it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f;  // metres to the facades around the listener; how much of the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0;  // inside: 1 in a shut car. radio: how loud the car's set is from here. theme: the tape as music of the title, from no place at all
  float slow = 1, tape = 1, master = .85f;  // pitch of the world in slow motion, speed of the music
};
struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put() { return s[back]; }
  void send() { back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3; }
  const Scene &get() {
    if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
    return s[front];
  }
};  // three copies: the writer and the reader each own one, the freshest waits in the middle

struct Mixer {
  static constexpr float SR = 44100;
  enum { CH = 32, VN = 56, QN = 256, RIDES = 7, ECHO = 65536, LINES = 8, HALL = 8192 };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
  };
  struct Voice {
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, echo = 0;
    bool near = false;
  };  // near: at the listener's own place, never muffled by the car around him
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Radio radio;
  std::atomic<bool> music{true};
  std::atomic<int> station{0};
  PlatformAudioOut<Mixer> audioOut;
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  Hiss nz{12345};
  int turn[SX_N] = {};
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f, dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0, popL = 0,
        popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {}, hornT = 6, lim = 1, brown = 0, pink = 0, roofHit = 0, roofHit2 = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair, plate[4];
  struct Bubble {
    float s = 0, c = 1, step = 0, fade = 0, amp = 0;
  } bubble[12];
  int bubbleAt = 0;
  Svf boughF[3], sigh;
  float bough[3] = {.7f, .9f, .6f}, boughTo[3] = {.7f, .9f, .6f}, breeze = .7f, puffTo = 1, sighB = 0;
  struct Skitter {
    float left = 0, next = 0, gap = 0, amp = 0, e = 0, pan = 0;
    Svf f;
  } skitter[3];
  int skitterAt = 0;
  float knock = 0, knockT = 0, knockE = 0, dark = 0, dark2 = 0, coarse = 1, coarseTo = 1, sheet = 0, sheetT = 0, deep = 0;  // trucks chattering along a rail, wheels on a steel plate
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {}, hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2];
  Ride ride[RIDES];
  Siren siren[3];
  TrainVoice train[2];
  struct Amb {
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0, inside = 0,
          street = .5f, sub = 0, heli = 0, hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3], tin[2];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0, subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0, blade = 0,
        tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0, fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4}, workT = 3, barkT = 25,
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, tuneP = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
        was[2] = {}, gone[2] = {};
  float lump = 0, lumpTo = 0, wind_ = .8f, windTo = .8f, gush = 1, gushTo = 1;
  int heard = 0, workKind = 0;
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;


  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH], ech[CH];
  struct Ease {
    float dt;
    float operator()(float &v, float t, float rate) const {
      float o = v;
      v += (t - v) * (1 - expf(-rate * dt));
      if (fabsf(v) < 1e-5f && t == 0) v = 0;
      return o;
    }
  };
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i);
  float uni() { return .5f + .5f * nz(); }
  void spawn(int t, float vol, float pan, float pitch, int wait = 0, int var = -1, float dull = 0, bool near = false);
  void render(float *L, float *Rr, int n);
  void add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r);
  void chunk(float *L, float *Rr, int n);
  void board(int n, const Ease &ease);
  void places(int n, const Ease &ease);
  void air(int n, const Ease &ease);
  void copter(float *x, int n);
  void chance(float dt);
  void vehicles(int n);
  void trains(int n);
  void tunes(int n, const Ease &ease);
  void shots(int n);
};

Wave audioBuildTape();
std::vector<Wave> audioBuildNoise(int k);
void audioBuildMurmur(int half, Wave out[2]);

// Renders GRIDLOCK '02 sound effects to WAV files without starting the game. Built and run by tools/sfx_lab.py.
//   sfx_lab <outdir> all|raw|mix|scenes|stats|hash [name-filter]
#include <sys/stat.h>

#include <chrono>
#include <map>

#include "audio/audio_dsp.h"

static const char *NAMES[] = {
#include "sfx_names.inc"  // generated from enum Sfx
};
static_assert(sizeof(NAMES) / sizeof(*NAMES) == SX_N, "stale sfx_names.inc");

static std::string gOut, gFilter;
static bool wanted(const std::string &n) { return gFilter.empty() || n.find(gFilter) != std::string::npos; }

static void writeWav(const std::string &path, const std::vector<float> &x, int ch) {
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) {
    fprintf(stderr, "cannot write %s\n", path.c_str());
    exit(1);
  }
  auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, f); };
  auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, f); };
  const uint32_t bytes = (uint32_t)x.size() * 4;
  fwrite("RIFF", 1, 4, f), u32(36 + bytes), fwrite("WAVEfmt ", 1, 8, f), u32(16), u16(3), u16((uint16_t)ch), u32(44100), u32(44100 * 4 * ch), u16((uint16_t)(4 * ch)), u16(32);
  fwrite("data", 1, 4, f), u32(bytes), fwrite(x.data(), 4, x.size(), f);
  fclose(f);
}

// How far each sound carries. The old source keeps this table inside the game code, so it is repeated here for before/after comparisons.
static float reachOf(int s) {
#ifdef LAB_OLD
  switch (s) {
    case SX_BOOM: case SX_COLLAPSE: return 90;
    case SX_CREAK: return 42;
    case SX_SHOT: return 38;
    case SX_SMG: return 32;
    case SX_CRASH: return 22;
    case SX_GLASS: case SX_SCREAM: case SX_WHISTLE: return 15;
    case SX_BACKFIRE: return 18;
    case SX_HORN: return 30;
    case SX_STEP: case SX_STEP_SOFT: case SX_STEP_METAL: case SX_STEP_WOOD: case SX_STEP_WET: return 3.2f;
    case SX_CLICK: case SX_RELOAD: case SX_SWING: return 5;
    case SX_BLOWOUT: return 20;
    case SX_CHATTER: return 7;
    case SX_PHONE: return 14;
    default: return 11;
  }
#else
  return sfxReach(s);
#endif
}

// Runs jobs 0..n-1 on a few threads.
static void spread(int n, const std::function<void(int)> &f) {
  std::atomic<int> at{0};
  std::vector<std::thread> crew;
  for (int i = 0, c = std::max(1, std::min(6, (int)std::thread::hardware_concurrency() - 2)); i < c; i++)
    crew.emplace_back([&] {
      for (int k; (k = at++) < n;) f(k);
    });
  for (auto &t : crew) t.join();
}
static std::vector<Wave> gBank[SX_N];  // made once, shared by every clip

struct Lab {
  std::unique_ptr<Mixer> m{new Mixer};
  void fill(int only = -1) {
    for (int k = 0; k < SX_N; k++)
      if (only < 0 || k == only) {
        m->bank[k] = gBank[k];
        m->up[k].store(true);
      }
  }
  static Scene quiet() {
    Scene s;
    s.hum = 0, s.core = 0, s.street = .6f;
    for (float &w : s.wall) w = 200;
    s.wall[1] = 14, s.wall[4] = 17;
    return s;
  }
  std::vector<float> run(float secs, const std::function<void(float, Scene &)> &fn) {
    std::vector<float> out;
    float L[735], R[735];
    for (int f = 0; f < (int)(secs * 60); f++) {
      m->post.put() = quiet();
      fn(f / 60.f, m->post.put());
      m->post.send();
      m->render(L, R, 735);
      for (int i = 0; i < 735; i++) out.push_back(L[i]), out.push_back(R[i]);
    }
    return out;
  }
};

struct SceneDef {
  const char *name;
  float secs;
  std::function<void(Mixer &, float, Scene &)> fn;
};

static RideIn car(int kind, float rpm, float load, float speed) {
  RideIn r;
  r.key = 7, r.kind = kind, r.own = true, r.engine = true, r.rpm = rpm, r.load = load, r.speed = speed, r.gain = .85f;
  return r;
}
// Skid events as the physics sends them: one every quarter second, on top of the continuous slide of the car.
static float slipEvents(float t, float slide) {
#ifdef LAB_OLD
  const float since = fmodf(t, .25f);
  return std::max(sat((.20f + .35f * slide) * 1.7f) - since * 3, smooth(.30f, 1.f, slide));
#else
  SkidHold h;
  for (float u = 0; u <= t; u += 1 / 60.f) {
    if (fmodf(u, .25f) < 1 / 60.f) h.feed(sat((.20f + .35f * slide) * 1.7f));
    h.tick(1 / 60.f);
  }
  return std::max(h.v, smooth(.30f, 1.f, slide));
#endif
}
enum { K_CAB, K_SEDAN, K_COMPACT, K_SPORT, K_MUSCLE, K_SUV, K_LIMO, K_POLICE, K_VAN, K_TRUCK, K_BUS, K_SBIKE, K_CHOPPER, K_SCOOTER, K_BMX, K_ELECTRIC };

static std::vector<SceneDef> scenes() {
  std::vector<SceneDef> v;
  auto slide = [](int kind, float wet, float soft, float gain, float dull, bool engine) {
    return [=](Mixer &, float t, Scene &s) {
      const float sp = std::max(0.f, 19 - 6.5f * t), on = t > .35f && sp > .6f ? sat((t - .35f) * 7) * sat(sp / 3) : 0;
      RideIn r = car(kind, 1400 + sp * 60, 0, sp);
      r.engine = engine, r.slip = on > 0 ? slipEvents(t, (.55f + .35f * sinf(t * 2.1f)) * on) * sat(on * 4) : 0, r.spray = wet, r.soft = soft, r.gain = gain, r.dull = dull, r.own = gain > .5f;
      s.ride[0] = r, s.wet = wet;
    };
  };
  v.push_back({"skid_handbrake", 3.4f, slide(K_SEDAN, 0, 0, .85f, 0, true)});
  v.push_back({"skid_only", 3.4f, slide(K_SEDAN, 0, 0, .85f, 0, false)});
  v.push_back({"skid_muscle", 3.4f, slide(K_MUSCLE, 0, 0, .6f, 0, false)});
  v.push_back({"skid_far", 3.4f, slide(K_SEDAN, 0, 0, .22f, .35f, false)});
  v.push_back({"skid_wet", 3.4f, slide(K_SEDAN, 1, 0, .85f, 0, false)});
  v.push_back({"skid_grass", 3.4f, slide(K_SEDAN, 0, 1, .85f, 0, false)});
  v.push_back({"skid_truck", 3.4f, slide(K_TRUCK, 0, 0, .85f, 0, false)});
  v.push_back({"skid_motorbike", 3.4f, slide(K_SBIKE, 0, 0, .6f, 0, false)});
  v.push_back({"skid_bmx", 3.4f, slide(K_BMX, 0, 0, .85f, 0, false)});
  v.push_back({"skid_light", 2.4f, [](Mixer &, float t, Scene &s) {
                 RideIn r = car(K_CAB, 1500, 0, 11);
                 r.engine = false, r.slip = t > .3f && t < 1.9f ? .16f + .10f * sinf(t * 5) : 0;
                 s.ride[0] = r;
               }});
  v.push_back({"burnout", 3.2f, [](Mixer &, float t, Scene &s) {
                 RideIn r = car(K_MUSCLE, 1000 + 4200 * sat(t * 2), sat(t * 3), .8f);
                 r.gain = .6f, r.slip = t > .3f ? .95f : 0;
                 s.ride[0] = r;
               }});
  v.push_back({"scrape_metal", 2.6f, [](Mixer &, float t, Scene &s) {
                 RideIn r = car(K_SEDAN, 0, 0, 12);
                 r.engine = false, r.scrape = t > .3f && t < 2 ? .45f + .3f * sinf(t * 6) : 0;
                 s.ride[0] = r;
               }});
#ifndef LAB_OLD
  // one stop to the next, in the car and on the platform
  auto ride = [](float t) {
    TrainIn q;
    q.key = 1, q.speed = t < 1 ? 0 : t < 15 ? 1.1f * (t - 1) : t < 18 ? 15.4f : std::max(0.f, 15.4f - 1.2f * (t - 18)), q.power = t < 1 ? 0 : t < 15 ? 1 : t < 18 ? 0 : q.speed > 0 ? -1 : 0;
    return q;
  };
  v.push_back({"train_ride", 33, [ride](Mixer &, float t, Scene &s) { s.train[0] = ride(t), s.train[0].aboard = true, s.train[0].gain = .40f; }});
  v.push_back({"train_arrives", 16, [](Mixer &, float t, Scene &s) {  // it comes out of the tunnel and stops
                 TrainIn &q = s.train[0];
                 const float left = std::max(0.f, 12.9f - t), d = t < 12.9f ? .6f * left * left : 0, x = std::max(0.f, d - 36);
                 q.key = 1, q.speed = std::min(15.5f, 1.2f * left), q.power = left > 0 ? -1 : 0, q.gain = .62f / (1 + (x * x + 9) / 225), q.pan = -.7f * sat(x / 30), q.dull = sat((x - 12) / 190) * .7f;
               }});
  v.push_back({"scrape_wall", 4, [](Mixer &, float t, Scene &s) {  // as in the game: engine running, contacts reported at random, the car slowing down
                 SkidHold h{0, 0, 0, .46f, 6};
                 uint32_t z = 7;
                 for (float u = 0; u <= t; u += 1 / 60.f) {
                   z = z * 1664525u + 1013904223u;
                   if (u > .4f && u < 3.2f && (z >> 16) % 100 < 17) h.feed(sat((.22f + .5f * sat((16 - 3.5f * u) / 18)) * 1.5f));
                   h.tick(1 / 60.f);
                 }
                 RideIn r = car(K_CAB, 2600 - 350 * t, .4f, 16 - 3.5f * t);
                 r.scrape = h.v;
                 s.ride[0] = r;
               }});
  v.push_back({"scrape_bare", 4, [](Mixer &, float t, Scene &s) {  // the same without the engine
                 SkidHold h{0, 0, 0, .46f, 6};
                 uint32_t z = 7;
                 for (float u = 0; u <= t; u += 1 / 60.f) {
                   z = z * 1664525u + 1013904223u;
                   if (u > .4f && u < 3.2f && (z >> 16) % 100 < 17) h.feed(sat((.22f + .5f * sat((16 - 3.5f * u) / 18)) * 1.5f));
                   h.tick(1 / 60.f);
                 }
                 RideIn r = car(K_CAB, 2600 - 350 * t, .4f, 16 - 3.5f * t);
                 r.engine = false, r.scrape = h.v;
                 s.ride[0] = r;
               }});
#endif
  static const char *KN[] = {"cab", "sedan", "compact", "sport", "muscle", "suv", "limo", "police", "van", "truck", "bus", "sportbike", "chopper", "scooter"};
  for (int k = 0; k < 14; k++) {
    static std::string names[28];
    names[k] = std::string("engine_") + KN[k], names[14 + k] = std::string("idle_") + KN[k];
    v.push_back({names[k].c_str(), 6, [k](Mixer &, float t, Scene &s) {
                   const MotorSpec &q = MOTOR[k];  // idle, a pull through two gears, lift off
                   float rpm = q.idle, load = 0, sp = 0;
                   if (t > 1 && t < 2.8f) rpm = lerp(q.idle, q.red * .92f, (t - 1) / 1.8f), load = 1, sp = (t - 1) * 7;
                   else if (t >= 2.8f && t < 4.6f) rpm = lerp(q.red * .58f, q.red * .92f, (t - 2.8f) / 1.8f), load = 1, sp = 12.6f + (t - 2.8f) * 5;
                   else if (t >= 4.6f) rpm = lerp(q.red * .9f, q.red * .4f, (t - 4.6f) / 1.4f), load = 0, sp = 21 - (t - 4.6f) * 4;
                   s.ride[0] = car(k, rpm, load, sp);
                 }});
    v.push_back({names[14 + k].c_str(), 3, [k](Mixer &, float, Scene &s) { s.ride[0] = car(k, MOTOR[k].idle, 0, 0); }});
  }
  auto bike = [](float speed, bool pedal, bool own) {
    RideIn r = car(K_BMX, 0, 0, speed);
    r.engine = false, r.pedal = pedal ? std::max(3.5f, speed / .25f / 2.5f) : 0, r.own = own;
    return r;
  };
  v.push_back({"bmx_pedal", 5, [bike](Mixer &, float t, Scene &s) { s.ride[0] = bike(std::min(8.f, 2 + 2 * t), true, true); }});
  v.push_back({"bmx_coast", 5, [bike](Mixer &, float t, Scene &s) { s.ride[0] = bike(8 - 1.3f * t, false, true); }});
  v.push_back({"bmx_ride", 8, [bike](Mixer &, float t, Scene &s) {  // away, coasting, a few more turns, coasting to a stop
                 const float sp = t < 3 ? 1 + 2.3f * t : t < 4.5f ? 7.9f - .5f * (t - 3) : t < 5.5f ? 7.1f + (t - 4.5f) : std::max(0.f, 8.1f - 2.9f * (t - 5.5f));
                 s.ride[0] = bike(sp, t < 3 || (t > 4.5f && t < 5.5f), true);
               }});
#ifndef LAB_OLD
  for (bool own : {true, false})
    v.push_back({own ? "cart_ride" : "cart_near", 10, [own](Mixer &, float t, Scene &s) {  // the pedal goes down, full speed, lifting off, on again over grass, stop
                   const float sp = t < 1 ? 0 : t < 4 ? 6.7f * (1 - expf(-(t - 1) * 1.1f)) : t < 5.5f ? 6.4f - 1.6f * (t - 4) : t < 7.5f ? 4 + .9f * (t - 5.5f) : std::max(0.f, 5.8f - 3.6f * (t - 7.5f));
                   RideIn r = car(K_ELECTRIC, 0, (t > 1 && t < 4) || (t > 5.5f && t < 7.5f) ? .9f : 0, sp);
                   r.soft = t > 5.5f, r.own = own;
                   if (!own) r.gain = .4f, r.dull = .1f;
                   s.ride[0] = r;
                 }});
#endif
  v.push_back({"passby", 5, [](Mixer &, float t, Scene &s) {
                 const float x = (t - 2.5f) * 16, d = sqrtf(x * x + 16);
                 RideIn r = car(K_SEDAN, 2300, .35f, 16);
                 r.own = false, r.gain = .85f / (1 + d * d / 56), r.pan = clampf(x / (d + 3), -.85f, .85f), r.dop = 340 / (340 + 16 * x / d), r.dull = sat((d - 10) / 200) * .7f;
                 s.ride[1] = r;
               }});
  v.push_back({"tyres_faster", 5, [](Mixer &, float t, Scene &s) { RideIn r = car(K_SEDAN, 0, 0, 6 + 6 * t); r.engine = false; s.ride[0] = r; }});
  v.push_back({"tyres_drive", 5, [](Mixer &, float, Scene &s) { s.ride[0] = car(K_SEDAN, 2300, .3f, 24); }});
  v.push_back({"tyres_wet", 4, [](Mixer &, float, Scene &s) { RideIn r = car(K_SEDAN, 0, 0, 20); r.engine = false, r.spray = 1; s.ride[0] = r; }});
  v.push_back({"tyres_roll", 3, [](Mixer &, float, Scene &s) { RideIn r = car(K_SEDAN, 0, 0, 24); r.engine = false; s.ride[0] = r; }});
  v.push_back({"horn_cab", 2, [](Mixer &, float t, Scene &s) { RideIn r = car(K_CAB, 800, 0, 0); r.engine = false, r.horn = t > .2f && t < 1.3f; s.ride[0] = r; }});
  v.push_back({"horn_truck", 2, [](Mixer &, float t, Scene &s) { RideIn r = car(K_TRUCK, 800, 0, 0); r.engine = false, r.horn = t > .2f && t < 1.3f; s.ride[0] = r; }});
  for (int a = 1; a <= 3; a++) {
    static const char *n[] = {"", "plane_trainer", "plane_sport", "plane_jet"};
    v.push_back({n[a], 4, [a](Mixer &, float t, Scene &s) { RideIn r = car(K_SEDAN, 1500 + 4500 * sat(t / 3), .8f, 30); r.aircraft = a; s.ride[0] = r; }});
  }
  for (int b = 1; b <= 4; b++) {
    static const char *n[] = {"", "boat_jetski", "boat_outboard", "boat_sail", "boat_row"};
    v.push_back({n[b], 4, [b](Mixer &, float t, Scene &s) { RideIn r = car(K_SEDAN, 1500 + 4500 * sat(t / 3), .8f, 3 + 3 * t); r.boat = b; s.ride[0] = r; }});
  }
  v.push_back({"siren", 6, [](Mixer &, float t, Scene &s) { s.siren[0].key = 5, s.siren[0].gain = .1f, s.siren[0].near = t > 4; }});
  v.push_back({"helicopter", 5, [](Mixer &, float, Scene &s) { s.rotor = .3f, s.rotorNear = .8f; }});
  auto amb = [&](const char *n, float Scene::*f, float g) { v.push_back({n, 5, [=](Mixer &, float, Scene &s) { s.*f = g; }}); };
  amb("amb_rain", &Scene::rain, 1), amb("amb_roof", &Scene::roof, 1), amb("amb_leaves", &Scene::leaves, 1), amb("amb_water", &Scene::water, 1.4f), amb("amb_crickets", &Scene::crickets, 1);
  amb("amb_wind", &Scene::wind, .9f), amb("amb_fall", &Scene::fall, .8f), amb("amb_fire", &Scene::fire, .8f), amb("amb_hydrant", &Scene::hydrant, .8f), amb("amb_fountain", &Scene::fountain, .8f), amb("amb_steam", &Scene::steam, .8f);
  static const char *TN[] = {"talk_men", "talk_women", "talk_pair", "crowd_murmur"};
  for (int g = 0; g < 4; g++)
    v.push_back({TN[g], 8, [g](Mixer &m, float t, Scene &s) {  // people chatting two steps away, then the murmur of a busy corner
                   if (!m.talkUp.load()) {
                     for (int i = 0; i < 2; i++) {
                       Wave o[2];
                       audioBuildMurmur(i, o);
                       m.babble[i] = std::move(o[0]), m.babble[2 + i] = std::move(o[1]);
                     }
                     m.talkUp.store(true);
                   }
                   if (g < 3) s.chat[0] = {t < 4 ? 12u : 25u, g == 1, .5f, -.2f};
                   if (g == 2) s.chat[1] = {38u, true, .4f, .3f};
                   if (g == 3) s.crowd = .25f;
                 }});
  v.push_back({"amb_city", 6, [](Mixer &, float, Scene &s) { s.hum = 1, s.core = .9f; }});
  for (int g = 0; g < 6; g++) {
    static const char *n[] = {"board_asphalt", "board_slabs", "board_pavers", "board_wood", "board_metal", "board_brick"};
    v.push_back({n[g], 4, [g](Mixer &, float t, Scene &s) { s.roll = 2 + 1.6f * t, s.under = g; }});
  }
  v.push_back({"board_grind_metal", 2, [](Mixer &, float t, Scene &s) { s.grind = t > .2f && t < 1.6f ? .9f : 0, s.grindMetal = 1; }});
  v.push_back({"board_grind_stone", 2, [](Mixer &, float t, Scene &s) { s.grind = t > .2f && t < 1.6f ? .9f : 0, s.grindMetal = 0; }});
  return v;
}

int main(int argc, char **argv) {
  if (argc < 3) return fprintf(stderr, "usage: sfx_lab <outdir> raw|mix|scenes|stats|hash [filter]\n"), 2;
  gOut = argv[1];
  const std::string mode = argv[2];
  if (argc > 3) gFilter = argv[3];
  mkdir(gOut.c_str(), 0755);
  if (mode != "stats") spread(SX_N, [](int k) { gBank[k] = audioBuildNoise(k); });
  const bool all_ = mode == "all";
  if (all_ || mode == "raw") {
    for (int k = 0; k < SX_N; k++) {
      if (!wanted(NAMES[k])) continue;
      const auto &b = gBank[k];
      for (size_t i = 0; i < b.size(); i++) writeWav(gOut + "/raw_" + NAMES[k] + "_" + std::to_string(i) + ".wav", b[i], 1);
    }
  }
  if (all_ || mode == "mix") {
    // through the whole mixer, as the ears place it: beside the listener, across the street, a block away
    static const struct { const char *n; float d; } D[] = {{"near", 5}, {"mid", 25}, {"far", 70}};
    spread(SX_N, [&](int k) {
      if (!wanted(NAMES[k]) || gBank[k].empty()) return;
      {  // up to four variants in a row, right beside the listener
        Lab lab;
        lab.fill(k);
        const int n = std::min(4, (int)gBank[k].size());
        std::vector<float> at{.15f};
        for (int i = 0; i < n; i++) at.push_back(at.back() + std::min(4.f, gBank[k][i].size() / 44100.f) + (i % 3 == 0 ? .9f : i % 3 == 1 ? .35f : 1.5f));  // unevenly, or it becomes a beat
        int next = 0;
        writeWav(gOut + "/reel_" + NAMES[k] + ".wav", lab.run(std::min(12.f, at[n]), [&](float t, Scene &) {
                   if (next < n && t >= at[next]) lab.m->spawn(k, .7f, 0, 1, 0, next, 0, false), next++;
                 }), 2);
      }
      for (auto &q : D) {
        Lab lab;
        lab.fill(k);
        const float rf = reachOf(k), d = std::max(0.f, q.d - 4), vol = .7f / (1 + d / rf * (d / rf)), dull = sat((d - 12) / 260) * .8f;
        if (vol < .004f) continue;  // the game does not play it at all
        const float secs = std::min(5.f, lab.m->bank[k][0].size() / 44100.f + .7f);
        bool done = false;
        auto x = lab.run(secs, [&](float t, Scene &) {
          if (!done && t > .1f) lab.m->spawn(k, vol, 0, 1, 0, 0, dull, false), done = true;
        });
        writeWav(gOut + "/mix_" + NAMES[k] + "_" + q.n + ".wav", x, 2);
      }
    });
  }
  if (all_ || mode == "scenes") {
    const auto all = scenes();
    spread((int)all.size(), [&](int i) {
      const SceneDef &q = all[i];
      if (!wanted(q.name)) return;
      Lab lab;
      lab.fill();
      writeWav(gOut + "/scene_" + q.name + ".wav", lab.run(q.secs, [&](float t, Scene &s) { q.fn(*lab.m, t, s); }), 2);
    });
  }
  if (mode == "stats") {
    using C = std::chrono::steady_clock;
    size_t bytes = 0;
    double total = 0;
    std::vector<std::pair<double, int>> cost;
    Lab lab;
    for (int k = 0; k < SX_N; k++) {
      auto t0 = C::now();
      lab.m->bank[k] = audioBuildNoise(k);
      double ms = std::chrono::duration<double, std::milli>(C::now() - t0).count();
      lab.m->up[k].store(true);
      for (auto &w : lab.m->bank[k]) bytes += w.size() * 4;
      total += ms, cost.push_back({ms, k});
    }
    std::sort(cost.rbegin(), cost.rend());
    printf("one-shots: %.0f ms on one core, %.1f MB\n  slowest:", total, bytes / 1048576.);
    for (int i = 0; i < 6; i++) printf(" %s %.0f", NAMES[cost[i].second], cost[i].first);
    puts("");
    auto bench = [&](const char *n, const std::function<void(float, Scene &)> &f) {
      double best = 1e9;
      for (int i = 0; i < 5; i++) {
        auto t0 = C::now();
        lab.run(5, f);
        best = std::min(best, std::chrono::duration<double, std::milli>(C::now() - t0).count() / 5);
      }
      printf("mixer %-8s %.2f ms per second of sound\n", n, best);
    };
    bench("quiet", [](float, Scene &) {});
    auto traffic = [](float slip, float scrape) {
      return [=](float, Scene &s) {
        for (int k = 0; k < 7; k++) {
          s.ride[k] = car(k == 6 ? K_TRUCK : k, 2600, .6f, 14);
          s.ride[k].key = 10 + k, s.ride[k].own = !k, s.ride[k].gain = .4f, s.ride[k].slip = slip, s.ride[k].scrape = scrape;
        }
        s.hum = 1, s.leaves = .3f, s.wind = .2f;
      };
    };
    bench("traffic", traffic(0, 0));
    bench("mayhem", traffic(.8f, .5f));
  } else if (mode == "hash") {
    auto h = [](const Wave &w) {
      uint64_t x = 1469598103934665603ull;
      for (float v : w) {
        uint32_t u;
        memcpy(&u, &v, 4);
        x = (x ^ u) * 1099511628211ull;
      }
      return x;
    };
    for (int k = 0; k < SX_N; k++)
      if (wanted(NAMES[k])) {
        uint64_t x = 0;
        for (auto &w : gBank[k]) x = x * 31 + h(w);
        printf("%s %016llx\n", NAMES[k], (unsigned long long)x);
      }
    if (gFilter.empty()) {
      printf("tape %016llx\n", (unsigned long long)h(audioBuildTape()));
      for (int i = 0; i < 2; i++) {
        Wave o[2];
        audioBuildMurmur(i, o);
        printf("murmur%d %016llx %016llx\n", i, (unsigned long long)h(o[0]), (unsigned long long)h(o[1]));
      }
    }
  }
}

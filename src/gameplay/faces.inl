// ---- faces: who is saying what, where people look and what they feel --------------
// A face is worked out anew for every picture from the Snap, its time and the person's id. Lines of text are the one thing a Snap does not hold: they are
// remembered here together with the time at which they were said, so a replay finds them again.
struct Speech {
  struct Said {
    int key = -1;
    std::string text;
    float from = 0, to = 0, seen = 0, loud = 1, cross = 0;
    vec3 at, with;
  };  // key: see keyOf. to: when the voice stops, which is before the text goes away. at: the speaker's head, with: whoever he talks to
  static const int KEPT = 128;  // more than are said in the time a replay can reach back
  Said said[KEPT];
  int next = 0;
  float now = 0;
  static int keyOf(const NpcS &n, const Snap &s) { return &n >= s.npc && &n < s.npc + NPC_ALL ? (int)(&n - s.npc) << 16 | (uint16_t)n.id : cast(n.id - 900); }
  static int cast(int who) { return 1 << 28 | who; }
  void begin(float t) {
    if (t < now - 1)
      for (Said &q : said) q.key = -1;
    now = t;
  }
  // Called for every line for as long as it can be read. dur: how long that will be.
  void hear(int key, const char *text, float dur, vec3 at, vec3 with, float cross = 0) {
    for (Said &q : said)
      if (q.key == key && now - q.seen < .3f && q.text == text) {
        q.seen = now;
        return;
      }
    Said &q = said[next++ % KEPT];
    const size_t n = strlen(text);
    q.key = key, q.text = text, q.at = at, q.with = with, q.cross = cross;
    q.loud = cross > 0 || strchr(text, '!') ? 1.35f : 1.f;
    q.from = q.seen = now;
    q.to = now + std::min(std::max(.4f, dur - .25f), .1f + n * .064f);  // about 180 words a minute, or faster if the text will not stay for so long
  }
  void end() {
    for (Said &q : said)
      if (q.key >= 0 && q.seen < now) q.to = std::min(q.to, now);  // cut short
  }
  const Said *by(int key, float t) const {
    for (const Said &q : said)
      if (q.key == key && t >= q.from && t < q.to) return &q;
    return nullptr;
  }
  const Said *cast(float t, int but) const {  // what one of the cast or Dex is saying, except for one of them
    for (const Said &q : said)
      if (q.key >= 1 << 28 && q.key != but && t >= q.from && t < q.to) return &q;
    return nullptr;
  }
};
SHARED Speech gSpeech;

struct Mood {
  float fear = 0, anger = 0, pain = 0, joy = 0;
  void on(Expr &e) const {
    e.brow += .75f * fear - .50f * anger - .35f * pain + .30f * joy;
    e.knit += .85f * anger + .55f * pain - .80f * fear;
    e.lids += .45f * anger + .95f * pain + .25f * joy - .85f * fear;
    e.lips += .30f * fear + .55f * pain + .35f * joy - .12f * anger;
    e.smile += .70f * joy - .25f * (fear + pain) - .30f * anger;
    e.jaw += .11f * fear + .14f * pain;
    for (float *v : {&e.brow, &e.knit, &e.lids, &e.lips, &e.smile}) *v = clampf(*v, -1, 1);
  }
};
static bool faceSeen(const Skel &k, vec3 eye) {  // not from behind, where neither eyes nor mouth show
  const vec3 f = k.j[J_LOOK] - k.j[J_HEAD], d = eye - k.j[J_HEAD];
  return dot(f, d) > -.25f * len(f) * len(d);
}
static Expr aliveFace(float t, int id) {  // somebody with nothing special on his mind
  Expr e;
  gazeAt(e, t, id, nullptr, 0);
  e.blink = blinkAt(t, id);
  return e;
}
static void speakUp(Expr &e, Mood &m, const Speech::Said &q, float t) {
  sayLine(e, q.text.c_str(), t - q.from, q.to - q.from, q.loud);
  m.anger = std::max(m.anger, q.cross);
  e.brow += .22f * e.jaw;  // words that carry weight lift the brows a little
}
// n is one of s.npc, or one of the cast with 900 + CastId for an id. k: his skeleton as it is drawn, eye: the camera, lod: as for drawPerson.
static Expr npcFace(const NpcS &n, const Skel &k, const Snap &s, vec3 eye, int lod) {
  Expr e;
  const vec3 *j = k.j, hd = j[J_HEAD];
  const float t = s.t;
  const int id = n.id;
  Mood m;
  if (n.pose == PK_FALLEN || n.pose == PK_RAGDOLL) {  // eyes shut on the ground; open for as long as he is thrown about upright, and again when he gets up
    e.blink = n.pose == PK_FALLEN ? 1 : smooth(.80f, .50f, norm(j[J_CHEST] - j[J_PELVIS]).y);
    e.jaw = .07f * e.blink;
    m.pain = 1 - e.blink;
  }
  if (lod > 0 || e.blink == 1 || !faceSeen(k, eye)) return e;
  const int key = Speech::keyOf(n, s), slot = key < 1 << 28 ? key >> 16 : -1;
  const bool law = slot >= NPC_N;
  const vec3 dex = s.sk.j[J_HEAD];
  const float far = s.flags & SNF_HIDE ? 99 : len(dex - hd);
  vec2 a;
  bool looks = false;
  float share = 0, w = smooth(0, 1, n.phone);
  const auto to = [&](vec3 p, float part) {
    if (vec2 b; eyesTo(k, p, b)) a = b, looks = true, share = part;
    return looks;
  };
  // what he feels
  m.fear = n.pose == PK_HANDSUP ? .8f : n.pose == PK_COWER ? 1 : n.pose == PK_RUN ? sat(n.b * 1.3f) : .6f * sat(n.react * 1.4f) * !law;
  m.anger = n.pose == PK_PUNCH ? .9f : n.pose == PK_AIM ? .75f : law && n.pose == PK_RUN ? .4f * (1 - m.fear) : 0;
  if (n.hold == HD_LIMP) m.pain = std::max(m.pain, .7f * w);
  m.joy = n.pose == PK_NONE || n.pose == PK_SIT ? sat(n.cheer * 1.3f) * (1 - m.fear) : 0;
  m.joy = std::max(m.joy, .35f * n.clap * (1 - m.fear));
  // what the mouth does
  if (const Speech::Said *q = gSpeech.by(key, t)) speakUp(e, m, *q, t);
  else if (n.talk > .1f && n.pose != PK_COWER) chatter(e, t, id, sat(n.talk * 1.3f - .1f));
  else if (n.cheer > .25f && n.react < .4f) chatter(e, t * .8f, id, 1.5f * n.cheer);
  else if (n.speed > 2.5f) e.jaw = .13f + .05f * sinf(n.phase);  // out of breath
  else if (n.hold == HD_EAT && w > .5f) {  // see personSkel for when the food arrives
    const float u = fmodf(t * .30f + id * .61f, 1.f);
    e.jaw = std::max(.50f * smooth(.09f, .17f, u) * smooth(.36f, .27f, u), .13f * smooth(.38f, .44f, u) * smooth(1.f, .92f, u) * sat(.4f + sinf(t * 8.6f + id)));
  }
  // where he looks: at whoever is talking, at the one he talks to, at a skater who made him turn his head, or at Dex when he comes close
  const Speech::Said *other = slot < 0 ? gSpeech.cast(t, key) : nullptr;
  if (m.anger > .5f || n.pose == PK_HANDSUP) to(dex, .92f);
  else if (slot < 0) {
    if (gSpeech.by(key, t)) to(dex, .55f);
    else if (other) to(other->key == Speech::cast(0) ? dex : other->at, .80f);
    else if (far < 5) to(dex, .45f);
  } else if (n.pose == PK_NONE || n.pose == PK_SIT) {
    if (!(far < 26 && fabsf(n.gaze) > .06f && to(dex, .75f) && fabsf(a.x) < .35f)) {
      looks = false;
      const NpcS *near_ = nullptr;
      float best = 2.6f;
      if (w < .5f || n.hold == HD_FOLD || n.hold == HD_SMOKE || n.hold == HD_EAT)
        for (const NpcS &o : s.npc) {
          if (o.id < 0 || &o == &n || fabsf(o.p.x - n.p.x) > 2.6f || fabsf(o.p.z - n.p.z) > 2.6f) continue;
          const float d = len(flat(o.p - n.p)) + (o.talk > .4f || n.talk > .4f ? 0 : 1.2f);
          if (d < best) best = d, near_ = &o;
        }
      if (!(near_ && to(near_->p + vec3{0, near_->pose == PK_SIT ? .80f : 1.56f, 0}, near_->talk > .4f ? .75f : .50f)) && far < 4) to(dex, .35f);
    }
  }
  gazeAt(e, t, id, looks ? &a : nullptr, share);
  if (n.hold == HD_TEXT || n.hold == HD_PAPER || n.hold == HD_MAP || n.hold == HD_TONGS) e.yaw *= 1 - .4f * w, e.pitch = std::max(lerp(e.pitch, -.20f + .5f * e.pitch, w), -EYE_DOWN);
  if (m.fear > .3f) e.yaw = clampf(e.yaw * 1.25f, -EYE_YAW, EYE_YAW);
  m.on(e);
  e.blink = std::max(e.blink, blinkAt(t, id));
  if (n.pose == PK_COWER) e.blink = std::max(e.blink, smooth(-.2f, .15f, sinf(t * 1.1f + id * 1.7f)));  // cannot look most of the time
  return e;
}
static Expr dexFace(const Snap &s, const Skel &k, vec3 eye) {
  Expr e;
  if (!faceSeen(k, eye)) return e;
  Mood m;
  const float v = len(s.vel), t = s.t;
  if (s.flags & SNF_BAIL) {  // thrown off: he squints at what is coming, and has his eyes shut when he has come to rest
    m.pain = .8f;
    e.blink = smooth(1.1f, .35f, v);
  } else
    m.anger = .45f * sat(len(s.aim) * 1.5f);
  const Speech::Said *me = gSpeech.by(Speech::cast(0), t), *q = me ? me : gSpeech.cast(t, Speech::cast(0));
  if (me) speakUp(e, m, *me, t);
  vec2 a;
  const vec3 at = me ? me->with : q ? q->at : vec3{};
  const bool looks = q && len(at - k.j[J_HEAD]) < 9 && eyesTo(k, at, a);
  gazeAt(e, t, 0, looks ? &a : nullptr, me ? .55f : .78f);
  if (!looks) e.yaw *= lerp(1.f, .4f, sat(v / 8)), e.pitch *= lerp(1.f, .5f, sat(v / 8));  // at speed he watches the road
  m.on(e);
  e.blink = std::max(e.blink, blinkAt(t, 0));
  return e;
}

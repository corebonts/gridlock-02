// ---- foley: sounds made from what makes them ---------------------------------
// Included by audio_dsp.cpp inside its unnamed namespace. A sound is built the way it comes about: something is hit (a force of a certain hardness), and things
// ring (bodies with many uneven resonances); air is pushed, cloth and feathers rustle, pieces fall and bounce. Nothing here is a bare sine or a gated hiss,
// because the ear takes those for a synthesiser at once. The voices keep the older tools in Foley.
struct Workshop : Noises {
  // A thing that rings. Every mode is a frequency, a decay (1/s) and a loudness.
  struct Body {
    struct Mode {
      float f, d, a;
    };
    std::vector<Mode> m;
  };
  // n modes spread over f0..f1. d0: decay of the lowest, dHi: how much faster 1 kHz higher dies, tilt: how much weaker each octave is.
  Body body(int n, float f0, float f1, float d0, float dHi, float tilt) {
    Body b;
    for (int i = 0; i < n; i++) {
      const float u = (i + r.r(-.42f, .42f)) / std::max(1, n - 1), f = f0 * powf(f1 / f0, clampf(u, 0, 1));
      b.m.push_back({f, (d0 + dHi * f * .001f) * r.r(.75f, 1.35f), powf(f / f0, -tilt) * r.r(.35f, 1)});
    }
    return b;
  }
  Body panel(float size = 1) { return body(56, 95 / size, 6800 / size, 26, 22, .22f); }        // sheet steel, painted and bolted down
  Body steel(float size = 1) { return body(20, 480 / size, 8800 / size, 34, 14, .10f); }       // a solid piece: a bracket, a bolt, a gun slide
  Body stone(float size = 1) { return body(16, 260 / size, 4600 / size, 130, 60, .35f); }      // concrete and brick hardly ring
  Body plank(float size = 1) { return body(18, 130 / size, 3400 / size, 85, 60, .45f); }       // wood and hard plastic
  Body shard(float size = 1) { return body(6, 2300 / size, 12500 / size, 70, 14, .05f); }      // a splinter of glass
  Body meat(float size = 1) { return body(12, 62 / size, 760 / size, 60, 170, .70f); }         // a body, a tyre, a sack

  // A blow: a push that lasts tc seconds. Short is hard and bright, long is soft and dull.
  static void hit(Wave &force, float at, float amp, float tc) {
    const int n = std::max(2, (int)(tc * SR)), i0 = (int)(at * SR);
    const float k = amp * 2 / n;
    for (int i = 0; i < n && i0 + i < (int)force.size(); i++) force[i0 + i] += k * (.5f - .5f * cosf(TAU * (i + .5f) / n));
  }
  // Lets a body answer to a force.
  static void ringOut(Wave &w, const Wave &force, const Body &b, float amp) {
    size_t a = 0, z = force.size();
    while (a < z && force[a] == 0) a++;
    while (z > a && force[z - 1] == 0) z--;
    // four modes at a time
    for (size_t k = 0; k < b.m.size(); k += 4) {
      float c[4] = {}, q2[4] = {}, g[4] = {}, y1[4] = {}, y2[4] = {}, slow = 1e9f;
      for (size_t j = 0; j < 4 && k + j < b.m.size(); j++) {
        const Body::Mode &m = b.m[k + j];
        if (m.f > SR * .45f) continue;
        const float q = expf(-m.d / SR), th = TAU * m.f / SR;
        c[j] = 2 * q * cosf(th), q2[j] = q * q, g[j] = m.a * amp * sinf(th);
        slow = std::min(slow, m.d);
      }
      const size_t end = std::min(w.size(), z + (size_t)(7.5f / slow * SR)), mid = std::min(z, end);
      auto run = [&](size_t i, size_t to, bool pushed) {
        for (; i < to; i++) {
          const float x = pushed ? force[i] : 0;
          float o = 0;
          for (int j = 0; j < 4; j++) {
            const float y = c[j] * y1[j] - q2[j] * y2[j] + x * g[j] + 1e-18f;
            y2[j] = y1[j];
            y1[j] = y;
            o += y;
          }
          w[i] += o;
        }
      };
      run(a, mid, true);
      run(mid, end, false);
    }
  }
  void strike(Wave &w, float at, const Body &b, float amp, float tc) {
    Wave f(w.size(), 0.f);
    hit(f, at, amp, tc);
    ringOut(w, f, b, 1);
  }
  // Something dropped: it bounces, each time sooner and softer.
  void bounce(Wave &force, float at, float amp, float tc, int n, float gap) {
    for (int k = 0; k < n; k++) {
      hit(force, at, amp * r.r(.7f, 1), tc * r.r(.8f, 1.3f));
      at += gap;
      gap *= r.r(.55f, .82f);
      amp *= r.r(.45f, .7f);
    }
  }
  // Coloured air: noise between two corners with a soft rise and fall. atk and dec in seconds; bend moves both corners over its life.
  void puff(Wave &w, float at, float atk, float dec, float lo, float hi, float amp, float bend = 1) {
    Svf l, h;
    const size_t i0 = (size_t)(at * SR), n = (size_t)((atk + dec * 5) * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float t = i / SR, e = t < atk ? .5f - .5f * cosf(PI * t / atk) : expf(-(t - atk) / dec) * smooth(atk + dec * 5, atk + dec * 4, t);
      if (i % 32 == 0) {
        const float k = powf(bend, std::min(1.f, t / (atk + dec * 2)));
        l.set(hi * k, .6f);
        h.set(lo * k, .6f);
      }
      w[i0 + i] += h.hp(l.lp(nz())) * e * amp;
    }
  }
  // The weight of a blow: a short heave of low noise. Not a falling sine, which is how a drum machine makes a kick.
  void thump(Wave &w, float at, float f0, float f1, float dec, float amp) {
    Svf l, h;
    h.set(f1 * .7f, .6f);
    float b = 0;
    const size_t i0 = (size_t)(at * SR);
    for (size_t i = 0; i0 + i < w.size(); i++) {
      const float t = i / SR, e = expf(-t / dec);
      if (e < .0008f) break;
      if (i % 16 == 0) l.set(f1 * 1.6f + (f0 * 2.2f - f1 * 1.6f) * expf(-t * 60), .75f);
      b += (nz() - b) * .12f;
      w[i0 + i] += h.hp(l.lp(b)) * e * amp * 9 * std::min(1.f, t * 1500);
    }
  }
  // The front of a shock wave: straight up, then a longer suck back.
  static void shock(Wave &w, float at, float len_, float amp) {
    const size_t i0 = (size_t)(at * SR);
    for (size_t i = 0; i < (size_t)(len_ * 8 * SR) && i0 + i < w.size(); i++) {
      const float t = i / SR / len_;
      w[i0 + i] += amp * (1 - t) * expf(-1.1f * t);
    }
  }
  // What a street gives back after a bang: first a few slaps off the walls, then a wash that darkens.
  void street(Wave &w, float at, float dec, float bright, float amp) {
    for (int k = 0; k < 5; k++) puff(w, at + .028f + .031f * k + r.r(0, .016f), .003f, .016f + .006f * k, 180, bright * (1.1f - .15f * k), amp * 1.5f * powf(.72f, (float)k));
    puff(w, at + .012f, .03f, dec, 90, bright * .75f, amp, .32f);
  }
  // Crumbs of sound: many tiny knocks, thick at first and thinning out. rate: how many, T: over how long.
  void crackle(Wave &force, float at, float T, int n, float amp, float tc0, float tc1, float bend = 2) {
    for (int i = 0; i < n; i++) {
      const float u = powf(r.f(), bend), big = r.f();
      hit(force, at + T * u, amp * (.15f + .85f * big * big * big) * (1 - .75f * u), r.r(tc0, tc1));
    }
  }
  // Stuff being torn, folded or ground: noise whose loudness is itself a shower of tiny events. grain: how long one lasts, n: how many a second.
  void tear(Wave &w, float at, float atk, float dec, float lo, float hi, float amp, float n, float grain, float bend = 1) {
    Svf l, h;
    float e = 0, s_ = 0;
    const float fall = expf(-1 / (grain * SR)), p = n / SR;
    const size_t i0 = (size_t)(at * SR), N_ = (size_t)((atk + dec * 6) * SR);
    for (size_t i = 0; i < N_ && i0 + i < w.size(); i++) {
      const float t = i / SR, env = t < atk ? t / atk : expf(-(t - atk) / dec) * smooth(atk + dec * 6, atk + dec * 5, t);
      if (r.f() < p) e = std::min(3.f, e + powf(r.f(), 3) * 3);
      e *= fall;
      s_ += (e - s_) * .12f;
      if (i % 32 == 0) {
        const float k = powf(bend, std::min(1.f, t / (atk + dec * 2)));
        l.set(hi * k, .6f);
        h.set(lo, .6f);
      }
      w[i0 + i] += h.hp(l.lp(nz() * s_)) * env * amp;
    }
  }
  // Panes and bottles: a few dozen splinters, each landing several times.
  void splinters(Wave &w, float at, float T, int n, float amp, float size = 1) {
    for (int i = 0; i < n; i++) {
      Wave f(w.size(), 0.f);
      const float t = at + T * powf(r.f(), 1.7f), s = r.r(.55f, 1.7f) * size;
      bounce(f, t, amp * r.r(.2f, 1) * expf(-(t - at) / T), .00012f, 2 + r.i(4), r.r(.025f, .10f));
      ringOut(w, f, shard(s), 1);
    }
  }

  // Leaves a finished sound: no rumble or offset, a given loudness (RMS of the loudest 50 ms), the peaks folded over softly, and a clean end.
  static void finish(Wave &w, float rms) {
    float lo = 0;
    for (float &v : w) {
      lo += (v - lo) * .0040f;
      v -= lo;
    }
    const size_t win = std::min(w.size(), (size_t)(.05f * SR));
    auto fold = [](float x) { return tanhf(x) * .94f; };
    size_t at = 0;  // the loudest stretch
    double e = 0, m = 1e-12;
    for (size_t i = 0; i < w.size(); i++) {
      e += w[i] * (double)w[i];
      if (i >= win) e -= w[i - win] * (double)w[i - win];
      if (e > m) m = e, at = i >= win ? i - win + 1 : 0;
    }
    float g = rms / (float)sqrt(m / win);
    for (int k = 0; k < 6; k++) {
      double q = 1e-12;
      for (size_t i = at; i < at + win; i++) {
        const float v = fold(w[i] * g);
        q += v * (double)v;
      }
      g *= powf(rms / (float)sqrt(q / win), 1.25f);
    }
    lo = 0;
    for (float &v : w) {  // folding bends the middle line a little, so level it once more
      v = fold(v * g);
      lo += (v - lo) * .0040f;
      v -= lo;
    }
    float top = 0;
    for (float v : w) top = std::max(top, fabsf(v));
    if (top > .97f)
      for (float &v : w) v *= .97f / top;
    const size_t f = std::min<size_t>(w.size() / 4, 1800);
    for (size_t i = 0; i < f; i++) {
      const float u = (float)i / f;
      w[w.size() - 1 - i] *= u * u;
    }
  }

  // An animal's throat: a train of sharp pulses, never quite even, through three hollows. pitch(u) in Hz and loud(u) over its life u = 0..1.
  template <class P, class E> void throat(Wave &w, float at, float secs, P pitch, E loud, const float (&f)[3], float q, float rough, float breath) {
    Svf a, b, c;
    a.set(f[0], q), b.set(f[1], q), c.set(f[2], q);
    float ph = 0, j = 0, k = 1, flow = 0;
    const size_t i0 = (size_t)(at * SR), n = (size_t)(secs * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n;
      j += (nz() - j) * .02f;
      ph += pitch(u) * (1 + rough * j) / SR;
      if (ph >= 1) ph -= 1, k = 1 + rough * .5f * nz();
      flow = (ph < .55f ? sinf(PI * ph / .55f) * ph * 1.9f : 0) * k;  // opens slowly, snaps shut
      const float x = flow - .30f + nz() * breath * (.3f + flow);
      w[i0 + i] += (a.bp(x) + b.bp(x) * .8f + c.bp(x) * .45f + x * .05f) * loud(u);
    }
  }

  // One bird beating its wings. The downstroke pushes a soft gulp of air, the feathers brush past each other all the time, and the outer ones whistle, up on the
  // way down and lower on the way back. That squeak is what says "bird"; and there is no edge anywhere, because a sharp start is what makes a wingbeat a shot.
  void wings(Wave &w, float at, float secs, float rate, float amp, float whistle, float rise, float floor_, float dark) {
    const float tone = r.r(.90f, 1.12f);
    Svf lo, md, hi, wh;
    float ph = 0, slow = 0, rag = 0, wp = 0, wq = 0, T = 1, k_ = 1;
    const size_t i0 = (size_t)(at * SR), n = (size_t)(secs * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float t = i / SR, u = t / secs;
      ph += rate * (1 - .24f * u) * T / SR;
      if (ph >= 1) {
        ph -= 1;
        T = r.r(.80f, 1.22f);
        k_ = r.r(.55f, 1);
      }
      const float a = .5f - .5f * cosf(TAU * ph), down = ph < rise ? smooth(0, rise, ph) : smooth(1, rise, ph) * smooth(1.15f, rise, ph), up = (1 - a) * (1 - a), away = 1 - .4f * u, f = (980 + 620 * smooth(.1f, .6f, ph)) * tone;
      if (i % 16 == 0) {
        lo.set((210 + 230 * down) * tone, .8f);
        md.set((620 + 520 * down) * tone * away * dark, .7f);
        hi.set((2300 + 700 * down) * tone * away * dark, .7f);
        wh.set(f, 7);
        rag += (r.r(.3f, 1.7f) - rag) * .12f;
      }
      const float x = nz(), y = nz();
      slow += (x - slow) * .20f;
      const float air_ = lo.bp(slow) * 6.0f * down * k_, feather = (md.bp(x) * .42f * (floor_ + (1 - floor_) * down) + hi.bp(y) * .055f * (.30f + .5f * down + .5f * up)) * rag;
      wp += f * (1 + .05f * y) / SR;
      wq += .74f * f * (1 + .05f * x) / SR;
      const float pipe = (wh.bp(x) * .55f + osc(wp) * .16f) * down * down + osc(wq) * .05f * up * up;
      w[i0 + i] += (air_ + feather + pipe * whistle) * amp * smooth(0, .05f, t) * powf(1 - u, 1.1f);
    }
  }

  std::vector<Wave> build(int kind) {
    std::vector<Wave> out;
    auto add = [&](Wave &w, float rms) {
      finish(w, rms);
      out.push_back(std::move(w));
    };
    switch (kind) {
      case SX_FLUTTER:
        for (int v = 0; v < 4; v++) {
          Wave w = len(2.1f);
          // birds that overlap, slow to rise and never quite silent between two beats: gated bursts are gunfire
          for (int k = 0; k < 3; k++) wings(w, (.10f + .02f * v) * k, 2.0f - .12f * k, r.r(6.8f, 8.3f), 1 - .28f * k, .7f, .38f, .42f, .85f);
          add(w, .15f);
        }
        break;
      case SX_CANOPY:
        for (int v = 0; v < 2; v++) {
          Wave w = len(2.0f);
          puff(w, 0, .07f, .05f, 60, 480, 2.4f, 1.6f);  // it fills
          puff(w, .02f, .06f, .035f, 500, 3000, .8f, 1.5f);
          Svf l, m, h;
          float e = 0, to = 1, next_ = .1f, rag = 1;
          for (size_t i = 0; i < w.size(); i++) {  // and then the cloth works in the wind, slack and taut by turns
            const float t = i / SR;
            if (t > next_) to = to > .5f ? r.r(.08f, .3f) : r.r(.6f, 1), next_ = t + r.r(.05f, .12f);
            e += (to - e) * (to > e ? .0011f : .0007f);
            if (i % 32 == 0) {
              l.set(170 + 160 * e, .7f), m.set(620 + 520 * e, .6f), h.set(3300 + 900 * e, .6f);
              rag += (r.r(.4f, 1.6f) - rag) * .3f;
            }
            const float x = nz(), y = nz();
            w[i] += (l.bp(x) * 1.0f * e + m.bp(y) * .48f * e * rag + h.bp(x) * .12f * (.3f + .7f * e) * rag) * smooth(.06f, .2f, t) * expf(-t * 1.1f);
          }
          add(w, .17f);
        }
        break;
      case SX_SHOT:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.25f);
          shock(w, 0, .00045f, 5);
          puff(w, 0, .0002f, .0070f, 900, 14000, 9, .5f);  // the crack
          puff(w, .0004f, .0006f, .022f, 160, 2600 + 250 * v, 6, .35f);
          thump(w, .0005f, 210, 74, .040f, 1.5f);
          street(w, 0, .20f, 4200 + 300 * v, 1.3f);
          Wave f(w.size(), 0.f);  // the slide goes back and forth
          hit(f, .018f, .5f, .0004f), hit(f, .043f, .6f, .0004f);
          ringOut(w, f, steel(1.2f), .30f);
          Wave c(w.size(), 0.f);  // the empty case on the pavement
          bounce(c, .46f + .05f * v, .09f, .00012f, 4, .11f);
          ringOut(w, c, body(5, 3100, 9800, 22, 5, .2f), .35f);
          add(w, .50f);
        }
        break;
      case SX_TRAIN_DOOR:
        for (int v = 0; v < 3; v++) {  // air let into the cylinder, two heavy leaves running in their tracks, and the thud when they arrive
          Wave w = len(1.75f), f(w.size(), 0.f);
          const float end = 1.16f + .05f * v;
          puff(w, 0, .012f, .070f, 700, 5200, 1.5f, .7f);
          hit(f, .030f, .8f, .0011f), hit(f, .052f, .5f, .0009f);  // the latch
          tear(w, .07f, .10f, .30f, 220, 1900, 1.7f, 420, .0035f, .9f);
          for (float t = .12f; t < end - .05f; t += r.r(.06f, .15f)) hit(f, t, r.r(.06f, .22f), .0014f);  // rollers over dirt in the track
          for (float t : {end, end + r.r(.018f, .04f)}) {
            hit(f, t, 1.3f, .0022f);
            puff(w, t, .002f, .020f, 90, 900, 2.6f, .7f);
          }
          ringOut(w, f, body(34, 150, 4200, 42, 30, .30f), 1.2f);
          puff(w, end + .03f, .010f, .075f, 900, 6000, .9f, .6f);
          add(w, .17f);
        }
        break;
      case SX_TRAIN_CHIME: {  // two notes struck on metal bars, heard through a small tired loudspeaker in the ceiling
        Wave w = len(2.1f), x(w.size(), 0.f);
        const float note[2] = {659.3f, 523.3f};
        for (int k = 0; k < 2; k++) {
          Body b;
          for (auto [m, d, a] : {std::array<float, 3>{1, 3.1f, 1}, {2.76f, 7, .34f}, {5.40f, 16, .16f}, {1.006f, 3.6f, .45f}, {2.02f, 5, .12f}}) b.m.push_back({note[k] * m, d, a});
          strike(x, .03f + .52f * k, b, 1, .0009f);
        }
        Svf lo, hi, box;
        lo.set(3600, .7f), hi.set(420, .7f), box.set(1250, 1.1f);
        for (size_t i = 0; i < w.size(); i++) {
          const float y = tanhf(x[i] * 2.4f) + nz() * .004f;
          w[i] = hi.hp(lo.lp(y)) + .5f * box.bp(y);
        }
        add(w, .11f);
      } break;
      case SX_TRAIN_HORN:
        for (int v = 0; v < 2; v++) {  // two trumpets on compressed air, one long blast, and what the tunnel makes of it
          const float secs = 1.25f + .35f * v;
          Wave w = len(secs + 1.3f);
          AirHorn a[2];
          for (AirHorn &q : a) q.bell(1);
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, on = t < secs ? 1.f : 0.f;
            w[i] = a[0].tick(311, on, .0016f, nz()) + .8f * a[1].tick(370, on, .0011f, nz());
          }
          for (int at : {2903, 4517, 7039, 9973})
            for (size_t i = w.size(); i-- > (size_t)at;) w[i] += w[i - at] * .17f;
          add(w, .34f);
        }
        break;
      case SX_GOLF_DRIVE:
        for (int v = 0; v < 3; v++) {  // a hollow titanium head: a hard crack that rings for an instant, up where a bell would be, and the tee goes flying
          Wave w = len(.42f), f(w.size(), 0.f);
          shock(w, 0, .00022f, 1.6f);
          hit(f, .0004f, 1, .00022f), hit(f, .0011f, .35f, .0003f);
          ringOut(w, f, body(9, 2700 + 130 * v, 9200, 46, 60, .22f), 1.1f);
          ringOut(w, f, body(7, 620, 2100, 130, 110, .3f), 1.5f);
          puff(w, 0, .0003f, .0055f, 900, 9000, 1.5f, .6f);
          puff(w, .004f, .010f, .050f, 300, 1800, .10f, .7f);
          add(w, .26f);
        }
        break;
      case SX_GOLF_IRON:
        for (int v = 0; v < 3; v++) {  // a forged blade takes the ball first, a click, and then the turf
          Wave w = len(.45f), f(w.size(), 0.f);
          hit(f, .0004f, 1, .00032f);
          ringOut(w, f, body(8, 1750 + 110 * v, 6800, 75, 80, .25f), 1.2f);
          puff(w, 0, .0003f, .0045f, 700, 7000, 1.1f, .6f);
          Wave g(w.size(), 0.f);
          hit(g, .005f, .9f, .0048f);
          ringOut(w, g, meat(.8f), 1.5f);
          tear(w, .004f, .006f, .032f, 350, 3200, .55f, 800, .0025f, .6f);
          add(w, .21f);
        }
        break;
      case SX_GOLF_PUTT:
        for (int v = 0; v < 3; v++) {  // a tap of milled brass
          Wave w = len(.16f), f(w.size(), 0.f);
          hit(f, .0005f, 1, .0006f);
          ringOut(w, f, body(6, 980 + 60 * v, 3900, 120, 130, .35f), 1);
          puff(w, 0, .0008f, .004f, 400, 2600, .35f, .6f);
          add(w, .10f);
        }
        break;
      case SX_GOLF_SAND:
        for (int v = 0; v < 3; v++) {  // the club goes in behind the ball, and a handful of sand comes down again
          Wave w = len(.95f);
          thump(w, 0, 190, 80, .030f, .9f);
          tear(w, 0, .004f, .055f, 300, 4200, 2.2f, 900, .0030f, .6f);
          tear(w, .22f + .03f * v, .10f, .13f, 1100, 6500, .30f, 420, .0016f, .8f);
          add(w, .17f);
        }
        break;
      case SX_GOLF_CUP:
        for (int v = 0; v < 3; v++) {  // it drops into a plastic cup and rattles round the bottom
          Wave w = len(.62f), f(w.size(), 0.f);
          hit(f, .002f, .45f, .0009f);
          bounce(f, .085f + .01f * v, 1, .0008f, 6, .085f);
          ringOut(w, f, body(9, 410 + 25 * v, 2900, 62, 70, .40f), 1.2f);
          ringOut(w, f, body(5, 2200, 5200, 150, 120, .2f), .25f);
          add(w, .15f);
        }
        break;
      case SX_APPLAUSE:
        for (int v = 0; v < 2; v++) {  // a dozen people clap politely, each at his own pace, and stop one after the other
          Wave w = len(3.9f);
          for (int k = 0; k < 13; k++) {
            const float far_ = r.r(.35f, 1), tone = r.r(780, 1500), gap = r.r(.19f, .29f), stop_ = r.r(1.9f, 3.3f);
            for (float t = r.r(.02f, .55f); t < stop_; t += gap * r.r(.88f, 1.14f)) {
              const float a = far_ * r.r(.6f, 1) * smooth(stop_ + .2f, stop_ - .9f, t);
              puff(w, t, .0012f, r.r(.0055f, .0085f), tone * .62f, tone * 2.1f, a);
              puff(w, t + .004f, .002f, .016f, tone * .4f, tone * 1.3f, a * .22f);
            }
          }
          for (int at : {1411, 2269, 3517})
            for (size_t i = w.size(); i-- > (size_t)at;) w[i] += w[i - at] * .10f;
          add(w, .11f);
        }
        break;
      case SX_RIFLE:  // a .50: a harder crack, a heavier and longer blow, the street answering, and then the bolt worked by hand
        for (int v = 0; v < 3; v++) {
          Wave w = len(2.1f);
          shock(w, 0, .0009f, 6);
          puff(w, 0, .0002f, .0090f, 700, 13000, 10, .45f);
          puff(w, .0004f, .0008f, .045f, 110, 2100 + 200 * v, 9, .32f);
          thump(w, .0005f, 170, 52, .085f, 2.4f);
          tear(w, .004f, .002f, .060f, 240, 3000, 3.0f, 420, .003f, .4f);
          street(w, .01f, .42f, 3400 + 250 * v, 2.0f);
          Wave f(w.size(), 0.f);
          auto clack = [&](float at, float a) {
            hit(f, at, a, .0005f), hit(f, at + r.r(.005f, .009f), a * .6f, .0004f);
            puff(w, at, .0006f, .0050f, 600, 5200, a * .22f);
          };
          const float t = .66f + .03f * v;  // up, back, forward, down
          clack(t, .7f);
          tear(w, t + .05f, .05f, .012f, 1000, 6000, .55f, 1600, .0011f);
          clack(t + .13f, 1.3f);
          tear(w, t + .29f, .05f, .010f, 1000, 6000, .55f, 1600, .0011f);
          clack(t + .37f, 1.5f);
          clack(t + .47f, .9f);
          ringOut(w, f, body(30, 380, 5200, 170, 34, .30f), .35f);
          Wave c(w.size(), 0.f);  // the big case lands
          bounce(c, t + .50f, .12f, .00014f, 4, .13f);
          ringOut(w, c, body(5, 2100, 7600, 26, 5, .2f), .35f);
          add(w, .58f);
        }
        break;
      case SX_SMG:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.55f);
          shock(w, 0, .0004f, 4);
          puff(w, 0, .0002f, .0055f, 1100, 14000, 8, .5f);
          puff(w, .0004f, .0006f, .015f, 200, 3000 + 200 * v, 5.5f, .4f);
          thump(w, .0005f, 200, 88, .024f, 1.2f);
          street(w, 0, .085f, 3800, .8f);
          Wave f(w.size(), 0.f);
          hit(f, .016f, .6f, .0004f), hit(f, .037f, .8f, .0004f);
          ringOut(w, f, steel(1.1f), .34f);
          add(w, .46f);
        }
        break;
      case SX_BACKFIRE:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.65f);
          float t = 0;
          for (int k = 0; k < 2 + v % 3; k++) {  // a stutter, never one clean bang: flame ripping out of a pipe
            const float a = k == 1 ? 1 : r.r(.35f, .8f);
            puff(w, t, .0008f, .012f, 130, 1700 + 150 * v, 4.2f * a, .5f);
            tear(w, t, .0008f, .026f, 180, 3400, 9.0f * a, 330, .003f, .45f);
            puff(w, t, .0003f, .003f, 1200, 8000, 1.8f * a);
            t += r.r(.028f, .085f);
          }
          street(w, .01f, .10f, 1900, .6f);
          add(w, .30f);
        }
        break;
      case SX_RICO:
        for (int v = 0; v < 5; v++) {
          Wave w = len(v < 3 ? .5f : .85f);
          shock(w, 0, .0002f, 1.5f);
          puff(w, 0, .0002f, .004f, 1500, 11000, 2.6f);
          puff(w, .0005f, .0008f, .014f, 260, 2400, 1.6f, .5f);
          strike(w, 0, stone(.7f), 14, .0003f);
          Wave f(w.size(), 0.f);
          crackle(f, .02f, .34f, 26, 1.1f, .0002f, .0006f, 1.6f);
          ringOut(w, f, stone(.35f), 1);
          if (v >= 3) {  // a bent bullet, tumbling away
            float ph = 0, tum = r.f(), j = 0;
            Svf s;
            const float d = .62f, f0 = 3300 + 500 * (v - 3);
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              const float u = i / (d * SR), fr = f0 * (.40f + .60f * expf(-u * 2.6f));
              j += (nz() - j) * .02f;
              tum += (95 - 50 * u) / SR;
              ph += fr * (1 + .25f * j + .018f * osc(tum)) / SR;
              if (i % 32 == 0) s.set(fr, 11);
              w[(size_t)(.004f * SR) + i] += (osc(ph) * .30f + osc(ph * 2.02f) * .08f + s.bp(nz()) * 1.2f) * (.55f + .45f * osc(tum)) * smooth(0, .04f, u) * powf(1 - u, 1.8f) * .9f;
            }
          }
          add(w, v < 3 ? .16f : .17f);
        }
        break;
      case SX_RELOAD: {  // catch, magazine out, magazine home with the heel of the hand, slide back and forward
        Wave w = len(1.10f), f(w.size(), 0.f);
        auto clack = [&](float at, float a) {  // held tight in two hands, so it knocks rather than rings
          hit(f, at, a, .0005f), hit(f, at + r.r(.005f, .009f), a * .6f, .0004f);
          puff(w, at, .0006f, .0050f, 600, 5200, a * 1.1f);
          puff(w, at, .0015f, .011f, 130, 900, a * 1.3f, .8f);
        };
        clack(.01f, .5f);
        tear(w, .03f, .04f, .030f, 900, 5200, 1.5f, 1300, .0012f);
        tear(w, .29f, .035f, .010f, 700, 4600, 1.7f, 1300, .0012f);
        clack(.34f, 1.4f);
        tear(w, .63f, .055f, .010f, 1100, 6500, 2.8f, 1700, .0011f);
        clack(.70f, 1.0f);
        tear(w, .765f, .022f, .006f, 1100, 6500, 2.4f, 1700, .0011f);
        clack(.79f, 1.8f);
        ringOut(w, f, body(30, 380, 5200, 170, 34, .30f), 1.3f);
        add(w, .13f);
      } break;
      case SX_STEP:
      case SX_STEP_SOFT:
      case SX_STEP_METAL:
      case SX_STEP_WOOD:
      case SX_STEP_WET:
        for (int v = 0; v < 8; v++) {  // a shoe is a dull knock, then the sole rolls and scuffs. A burst of bright noise is a clap, so the noise stays faint
          const bool metal = kind == SX_STEP_METAL, wood = kind == SX_STEP_WOOD, soft_ = kind == SX_STEP_SOFT, wet_ = kind == SX_STEP_WET;
          Wave w = len(metal ? .45f : .34f), f(w.size(), 0.f);
          const float roll = r.r(.075f, .105f), h = r.r(.85f, 1.15f), tc = soft_ ? .011f : metal ? .0016f : wood ? .0032f : .0042f;
          hit(f, .001f, 1, tc), hit(f, .010f, .35f, tc * 1.4f), hit(f, roll, .38f, tc * 1.9f);
          ringOut(w, f, body(16, 85 * h, 900, 95, 130, .55f), metal ? 2.6f : 3.2f);  // heel, leg and ground
          puff(w, 0, .006f, .016f, 70, 260 * h, 1.1f, .8f);
          if (metal) {  // an open steel tread: a dull clang, and the loose end of the grating chatters on its bolt
            Wave g(w.size(), 0.f);
            hit(g, .001f, 1, .0015f), hit(g, roll, .30f, .0020f);
            for (int k = 0; k < 4; k++) hit(g, .014f + .017f * k + r.r(0, .010f), r.r(.10f, .40f), .0006f);
            ringOut(w, g, body(64, 380 * h, 7600, 18, 10, .05f), 1.7f);
          }
          if (wood) ringOut(w, f, body(20, 150 * h, 1900, 48, 60, .45f), 2.6f);
          const float dust = soft_ ? .42f : wet_ ? .30f : metal ? .12f : wood ? .16f : .30f;
          tear(w, .012f, .035f, .022f, soft_ ? 350 : 900, soft_ ? 2400 : 4200, dust, 900, .0014f);
          tear(w, roll * (soft_ ? .6f : 1.f), soft_ ? .06f : .030f, soft_ ? .045f : .030f, soft_ ? 400 : 1100, soft_ ? 2800 : 5000, dust * .8f, 700, .0014f);
          if (wet_)
            for (int k = 0; k < 12; k++) drop(w, r.r(.015f, .22f), r.r(500, 2100), r.r(.03f, .11f));
          add(w, metal || wood ? .14f : .125f);
        }
        break;
      case SX_POP:
        for (int v = 0; v < 4; v++) {  // the tail cracks on the ground and the wheels leave it
          Wave w = len(.34f), f(w.size(), 0.f);
          hit(f, 0, 2.2f, .0005f), hit(f, .004f, 1.2f, .0009f);
          ringOut(w, f, body(26, 240 + 12.f * v, 5200, 62, 48, .18f), 1.5f);
          puff(w, 0, .0004f, .0055f, 700, 7000, 3.4f, .6f);
          puff(w, .001f, .002f, .013f, 150, 900, 1.8f, .7f);
          tear(w, .010f, .006f, .035f, 900, 6000, 1.7f, 330, .0014f);  // trucks and bearings rattle
          add(w, .27f);
        }
        break;
      case SX_LAND:
        for (int v = 0; v < 4; v++) {  // four wheels, never all at once, then the board under two feet
          Wave w = len(.50f), f(w.size(), 0.f);
          for (int k = 0; k < 4; k++) {
            const float t = k < 2 ? k * r.r(.002f, .006f) : r.r(.016f, .034f);
            hit(f, t, r.r(.9f, 1.5f), .0009f);
            puff(w, t, .0008f, .008f, 260, 3000, 1.8f, .6f);
          }
          ringOut(w, f, body(24, 170, 3600, 55, 50, .25f), 1.6f);
          puff(w, .003f, .004f, .028f, 80, 520, 3.4f, .7f);
          tear(w, .02f, .01f, .07f, 700, 6500, 2.2f, 230, .0020f);
          tear(w, .05f, .06f, .09f, 200, 1500, 1.4f, 300, .004f);  // rolling on
          add(w, .28f);
        }
        break;
      case SX_CATCH:
      case SX_CURB:
      case SX_JOINT:
      case SX_SHIFT:
        for (int v = 0; v < 4; v++) {
          const bool curb = kind == SX_CURB, joint = kind == SX_JOINT, gear = kind == SX_SHIFT;
          Wave w = len(gear ? .30f : .22f), f(w.size(), 0.f);
          const float t2 = gear ? .058f + .006f * v : curb ? .024f + .004f * v : .015f + .004f * v;
          for (float t : {0.f, t2}) {
            const float a = t > 0 ? gear ? 1.f : .55f : gear ? .5f : 1.f;
            if (joint && t > 0) break;
            hit(f, t, a, gear ? .0008f : .0014f);
            puff(w, t, .0012f, joint ? .006f : .009f, curb || joint ? 100 : 220, curb ? 1700 : joint ? 1300 : 2200, 2.0f * a, .6f);
          }
          ringOut(w, f, gear ? body(18, 420, 4200, 95, 50, .3f) : body(20, 180 + 10.f * v, 3300, 85, 55, .3f), 1.1f);
          if (gear) tear(w, .004f, .03f, .012f, 900, 4200, 1.0f, 500, .0015f);
          if (curb) tear(w, .004f, .006f, .03f, 700, 5000, 1.2f, 330, .0016f);
          add(w, joint ? .24f : gear ? .16f : .23f);
        }
        break;
      case SX_CLANK:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.60f), f(w.size(), 0.f);
          hit(f, 0, 2, .0003f), hit(f, .011f + .003f * v, 1.2f, .0004f), hit(f, .034f, .6f, .0004f);
          ringOut(w, f, body(38, 330 + 20.f * v, 8800, 17, 11, .10f), .5f);  // a crowded, uneven spectrum clanks, a tidy one chimes
          puff(w, 0, .0003f, .005f, 900, 9000, 2.6f);
          puff(w, .001f, .002f, .014f, 120, 700, 1.8f, .7f);
          tear(w, .01f, .008f, .05f, 1500, 8000, 1.6f, 280, .0015f);
          add(w, .24f);
        }
        break;
      case SX_SCRAPE:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.45f), f(w.size(), 0.f);
          tear(w, 0, .006f, .065f, 350, 4200, 9, 380, .0022f, .7f);
          crackle(f, 0, .22f, 60, 1.2f, .0004f, .0014f, 1.4f);
          ringOut(w, f, stone(1.1f), 1.2f);
          puff(w, 0, .002f, .018f, 110, 800, 1.6f, .7f);
          add(w, .24f);
        }
        break;
      case SX_BAIL:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.5f);
          for (float t : {0.f, .16f + .03f * v, .31f + .04f * v}) {  // hip, shoulder, hands
            const float a = t == 0 ? 1.f : t < .25f ? .6f : .35f;
            puff(w, t, .004f, .024f, 80, 650, 4.4f * a, .6f);
            tear(w, t, .006f, .045f, 300, 2600, 3.0f * a, 420, .003f);
          }
          tear(w, .05f, .06f, .10f, 700, 4500, 1.6f, 520, .002f);  // cloth along the ground
          Wave f(w.size(), 0.f);
          float t = .13f;
          for (int k = 0; k < 8; k++) {  // the board goes its own way
            const float a = powf(.78f, (float)k) * r.r(.6f, 1);
            hit(f, t, 1.5f * a, .0007f), hit(f, t + r.r(.006f, .02f), a, .0009f);
            puff(w, t, .0006f, .006f, 400, 4200, 1.5f * a);
            t += r.r(.05f, .17f);
          }
          ringOut(w, f, body(28, 210, 5200, 48, 38, .2f), 1.1f);
          add(w, .27f);
        }
        break;
      case SX_START:
        for (int v = 0; v < 2; v++) {  // the starter grinds the engine round, compression by compression, until it catches
          Wave w = len(1.5f);
          Svf a, b, c, d;
          a.set(330, 1.1f), b.set(1150, 1.6f), c.set(2700, 1.3f), d.set(120, .8f);
          float turn_ = 0, g_ = 0, j = 0, gv = 1, fire = 0, fp = 0;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, on = smooth(0, .02f, t) * smooth(.80f, .74f, t), sq = .5f + .5f * osc(turn_), sp = 1.18f - .46f * sq * sq;
            turn_ += (7.6f + v) * sp / SR;
            j += (nz() - j) * .01f;
            g_ += 205 * sp * (1 + 3.0f * j) / SR;
            if (g_ >= 1) g_ -= 1, gv = r.r(.35f, 1.3f);  // teeth, none like the last
            const float x = (expf(-g_ * 7) - .14f) * gv, n = nz();
            float o = (a.bp(x * .55f + n * .30f) * 1.5f + b.bp(x * .7f + n * .55f) * 1.0f + c.bp(x * .5f + n * .55f) * .7f) * on * (.55f + .45f * sq);
            const float run = smooth(.66f, .86f, t) * smooth(1.5f, 1.15f, t);
            fp += (34 + 30 * smooth(.7f, .95f, t) - 12 * smooth(.95f, 1.3f, t)) / SR;
            if (fp >= 1) fp -= 1, fire = r.r(.6f, 1.3f);
            fire *= .9975f;
            o += (d.bp(fire * 1.6f + n * fire * 1.1f) * 1.5f + a.bp(n * fire) * .9f) * run;
            w[i] = o;
          }
          add(w, .28f);
        }
        break;
      case SX_BLOWOUT:
        for (int v = 0; v < 3; v++) {  // a whole tyre of air lets go at once: a heavy "whump" with a ragged edge, a long gasp, and the flat carcass flopping round slower and slower
          Wave w = len(1.7f), f(w.size(), 0.f);
          const float h = r.r(.92f, 1.08f);
          puff(w, 0, .009f, .060f, 50, 330 * h, 24.0f, .55f);
          puff(w, .002f, .008f, .034f, 220, 1050 * h, 3.2f, .5f);
          hit(f, .002f, 1.2f, .0060f), hit(f, .024f, .6f, .007f);
          ringOut(w, f, meat(1.5f), 1.6f);
          tear(w, .008f, .012f, .060f, 300, 1900, 1.6f, 900, .0040f, .5f);  // the rubber splits
          puff(w, .015f, .05f, .26f, 340, 2300, 2.0f, .30f);  // and the air goes
          float t = .20f, gap = .082f, a = 1;
          for (int k = 0; k < 11; k++) {
            puff(w, t, .014f, .028f, 50, 300, 2.3f * a, .6f);
            t += gap * r.r(.93f, 1.07f), gap *= 1.09f, a *= .87f;
          }
          add(w, .36f);
        }
        break;
      case SX_HAMMER:
        for (int v = 0; v < 4; v++) {
          Wave w = len(2.0f), f(w.size(), 0.f);
          float t = 0;
          for (int k = 0; k < 3 + v % 3; k++) {
            const float a = r.r(.7f, 1.1f);
            hit(f, t, 1.6f * a, .0002f), hit(f, t + r.r(.012f, .03f), .3f * a, .0002f);  // it bounces once in the hand
            puff(w, t, .0003f, .004f, 1000, 9000, 2.4f * a);
            puff(w, t, .002f, .013f, 120, 900, 2.2f * a, .7f);
            t += r.r(.30f, .43f);
          }
          ringOut(w, f, body(18, 900 + 110.f * v, 9500, 24, 10, .15f), .55f);
          ringOut(w, f, plank(1.4f), 1.4f);
          street(w, 0, .08f, 1800, .2f);
          add(w, .20f);
        }
        break;
      case SX_PIGEON:
        for (int v = 0; v < 4; v++) {  // "oo-ROOO-coo": a throat that bubbles, breath and all
          Wave w = len(1.9f);
          Svf t1_, t2_;
          float ph = 0, j = 0, bub = 0;
          const float f0 = 285 + 22.f * v;
          struct { float at, d, a, b, roll, lv; } n[] = {{0, .22f, .94f, 1.05f, .25f, .6f}, {.27f, .70f, 1.02f, 1.20f, .85f, 1}, {1.02f, .20f, 1.08f, .98f, .3f, .7f}, {1.28f, .32f, 1.0f, .84f, .45f, .55f}};
          for (auto &q : n)
            for (size_t i = 0; i < (size_t)(q.d * SR); i++) {
              const float u = i / (q.d * SR), hz = f0 * (lerp(q.a, q.b, sinf(PI * .5f * u)) - .10f * smooth(.7f, 1, u));
              if (i % 32 == 0) t1_.set(hz * 1.02f, 3), t2_.set(hz * 2.1f, 2.5f);
              j += (nz() - j) * .015f;
              bub += 24.f * (1 + 2 * j) / SR;
              const float roll = .5f + .5f * osc(bub), m = 1 - q.roll * roll * roll;
              ph += hz * (1 + .30f * j + .025f * q.roll * osc(bub + .2f)) / SR;
              ph -= floorf(ph);
              const float src = tanhf(2.2f * osc(ph)) * .5f + nz() * .22f;
              w[(size_t)(q.at * SR) + i] += (t1_.bp(src) + .35f * t2_.bp(src)) * m * q.lv * smooth(0, .16f, u) * smooth(1, .72f, u);
            }
          add(w, .10f);
        }
        break;
      case SX_SAW:
        for (int v = 0; v < 2; v++) {  // a circular saw: it spins up, bites, labours, comes free
          Wave w = len(3.0f);
          Svf a, b, c;
          float p = 0, q = 0, j = 0, rag = 1;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, up = 1 - expf(-t * 7), off = smooth(2.95f, 2.2f, t), bite = smooth(.75f, .9f, t) * smooth(2.0f, 1.85f, t);
            const float hz = 104 * up * (.45f + .55f * off) * (1 - .20f * bite);
            if (i % 64 == 0) a.set(900 + 2200 * up, 1.2f), b.set(4200, 1), c.set(330, .9f), rag += (r.r(.4f, 1.6f) - rag) * .35f;
            j += (nz() - j) * .02f;
            p += hz * (1 + .5f * j) / SR, q += hz * 9.7f * (1 + .9f * j) / SR;
            p -= floorf(p), q -= floorf(q);
            const float n = nz(), motor = (p - .5f) * .8f, teeth = (q - .5f) * (.35f + .8f * bite);
            w[i] = (c.bp(motor + n * .2f) * .9f + a.bp(motor * .4f + teeth + n * (.35f + 1.5f * bite * rag)) * .8f + b.bp(teeth + n * (.25f + 1.8f * bite * rag)) * .5f) * up * (.25f + .75f * off) * smooth(3.0f, 2.8f, t);
          }
          add(w, .17f);
        }
        break;
      case SX_CREAK:
        for (int v = 0; v < 3; v++) {  // a girder under strain: it slips, holds, slips again, and the slips crowd together
          Wave w = len(1.5f), f(w.size(), 0.f);
          float t = .02f, gap = .030f;
          while (t < 1.25f) {
            hit(f, t, r.r(.3f, 1.2f) * smooth(0, .2f, t) * smooth(1.35f, .9f, t), .0011f);
            gap = clampf(gap * r.r(.80f, 1.24f), .005f, .034f);
            t += gap;
          }
          ringOut(w, f, body(30, 105 + 14.f * v, 2600, 9, 16, .35f), .8f);
          tear(w, .1f, .3f, .22f, 250, 2400, 2.2f, 60, .006f);
          for (int k = 0; k < 3; k++) puff(w, r.r(.2f, 1.1f), .0006f, .010f, 300, 4000, 1.4f);  // mortar cracks
          add(w, .28f);
        }
        break;
      case SX_COLLAPSE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(5.4f);
          tear(w, 0, .25f, .80f, 40, 520, 22, 26, .040f, .5f);   // floors letting go of each other
          tear(w, .1f, .3f, .75f, 160, 2600, 13, 90, .014f, .5f);  // brick and concrete pouring
          tear(w, .3f, .4f, .70f, 1200, 9000, 4.0f, 500, .003f, .6f);
          for (int k = 0; k < 9; k++) {
            const float t = .1f + k * .33f + r.r(0, .16f), a = expf(-k * .16f);
            puff(w, t, .004f, .07f, 45, 700, 7 * a, .4f);
            tear(w, t, .004f, .09f, 300, 4200, 6 * a, 200, .006f, .6f);
          }
          for (int k = 0; k < 26; k++) {
            Wave p(w.size(), 0.f);
            bounce(p, .4f + 3.2f * powf(r.f(), 1.2f), 7 * r.r(.3f, 1), .0009f, 3, r.r(.06f, .16f));
            ringOut(w, p, k % 3 == 0 ? panel(.8f) : k % 3 == 1 ? stone(1.4f) : plank(1.1f), .6f);
          }
          splinters(w, .3f, 2.4f, 24, .4f);
          puff(w, .6f, .8f, .9f, 60, 1100, 3.0f, .4f);  // the cloud rolls out
          add(w, .46f);
        }
        break;
      case SX_GULL:
        for (int v = 0; v < 4; v++) {  // "kyow, kyow, kyow": up fast, down slowly, hoarse
          Wave w = len(2.1f);
          float at = 0;
          for (int k = 0; k < 2 + v; k++) {
            const float d = (k == 0 ? .46f : .27f) * r.r(.9f, 1.1f), f0 = (640 + 45.f * v) * r.r(.88f, 1.12f), g_ = 1 - .11f * k;
            const float hollow[3] = {1350 + 60.f * v, 2500, 4100};
            throat(w, at, d, [&](float u) { return f0 * (.74f + .62f * smooth(0, .20f, u) - .50f * smooth(.28f, 1, u)); },
                   [&](float u) { return g_ * smooth(0, .07f, u) * smooth(1, .62f, u); }, hollow, 2.4f, .55f, .5f);
            at += d + r.r(.05f, .09f);
          }
          street(w, .05f, .12f, 2600, .012f);
          add(w, .16f);
        }
        break;
      case SX_BARK:
        for (int v = 0; v < 3; v++) {  // each bark is a cough of air with a voice in it
          Wave w = len(1.1f);
          float at = 0;
          for (int k = 0; k < 2 + v % 2; k++) {
            const float d = r.r(.13f, .17f), f0 = (430 - 95.f * v) * r.r(.93f, 1.07f), z = 1 - .16f * v, g_ = r.r(.8f, 1);
            const float mouth[3] = {760 * z, 1450 * z, 2900 * z};
            throat(w, at, d, [&](float u) { return f0 * (.70f + .55f * smooth(0, .22f, u) - .62f * smooth(.35f, 1, u)); },
                   [&](float u) { return g_ * smooth(0, .06f, u) * smooth(1, .30f, u); }, mouth, 1.7f, 1.1f, .9f);
            puff(w, at, .006f, .028f, 350, 2400 * z, .30f, .6f);
            at += d + r.r(.13f, .24f);
          }
          street(w, .02f, .10f, 1800, .03f);
          add(w, .20f);
        }
        break;
      case SX_SPLASH:
        for (int v = 0; v < 3; v++) {  // the slap, the hole closing with a gulp, and what went up coming down again
          Wave w = len(1.9f);
          puff(w, 0, .003f, .030f, 110, 1500, 3.2f, .5f);
          tear(w, .004f, .020f, .10f, 350, 5200, 6.0f, 600, .0035f, .6f);
          puff(w, .13f, .05f, .07f, 90, 520, 2.6f, 1.5f);
          tear(w, .16f, .14f, .20f, 700, 6500, 3.4f, 330, .0040f, .7f);
          for (int k = 0; k < 70; k++) {
            const float u = powf(r.f(), 1.5f);
            drop(w, .10f + 1.5f * u, r.r(350, 2600), r.r(.05f, .30f) * (1 - .7f * u));
          }
          add(w, .27f);
        }
        break;
      case SX_STROKE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.05f);
          puff(w, .02f, .05f, .07f, 120, 700, 1.5f, .8f);  // the arm goes in
          tear(w, .04f, .16f, .10f, 280, 2300, 2.6f, 260, .006f);
          tear(w, .38f, .10f, .08f, 500, 3600, 1.5f, 220, .004f);  // and comes out, dripping
          for (int k = 0; k < 34; k++) drop(w, r.r(.06f, .95f), r.r(260, 1500), r.r(.05f, .24f));
          add(w, .16f);
        }
        break;
      case SX_SPRAY:
        for (int v = 0; v < 2; v++) {  // the ball rattles in the can, then uneven bursts
          Wave w = len(2.2f), f(w.size(), 0.f);
          for (float t = .01f; t < .42f; t += r.r(.045f, .075f)) hit(f, t, r.r(.5f, 1), .0004f);
          ringOut(w, f, body(16, 1250, 7800, 60, 14, .2f), .55f);
          float at = .55f;
          for (int k = 0; k < 3; k++) {
            const float d = r.r(.16f, .52f), lv = r.r(.8f, 1.1f);
            Svf a, b;
            a.set(3300 + 350.f * k, .7f), b.set(7200, .7f);
            float fl = 1;
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              const float t = i / SR;
              if (i % 256 == 0) fl += (r.r(.6f, 1.35f) - fl) * .3f;
              const float x = nz();
              w[(size_t)(at * SR) + i] += (a.bp(x) * .55f + b.bp(x) * .7f) * fl * lv * smooth(0, .012f, t) * smooth(d, d - .03f, t) * .55f;
            }
            at += d + r.r(.07f, .16f);
          }
          add(w, .13f);
        }
        break;
      case SX_THUNDER:
        for (int v = 0; v < 3; v++) {  // one crooked bolt miles long: its near end arrives first, the rest rolls in behind it
          Wave w = len(7.5f);
          if (v == 1) {
            tear(w, 0, .02f, .16f, 300, 6000, 5, 260, .006f, .4f);
            puff(w, .04f, .02f, .30f, 50, 900, 4, .3f);
          }
          float t = v == 1 ? .15f : .0f;
          for (int k = 0; k < 13; k++) {
            const float u = k / 13.f, lv = r.r(.4f, 1.2f) * (1 - .6f * u);
            puff(w, t, r.r(.06f, .22f), r.r(.20f, .55f), 32, r.r(170, 620) * (1 - .5f * u), 4.5f * lv, .5f);
            t += r.r(.10f, .62f);
          }
          tear(w, .1f, .5f, 1.1f, 40, 420, 9, 22, .05f, .4f);
          add(w, .30f);
        }
        break;
      case SX_SHUTTER:
        for (int v = 0; v < 2; v++) {  // slats run off the drum faster and faster, then the bar meets the sill
          Wave w = len(1.7f), f(w.size(), 0.f);
          float t = .02f, gap = .058f;
          while (t < 1.02f) {
            const float a = r.r(.35f, 1);
            hit(f, t, a, .0007f), hit(f, t + gap * r.r(.3f, .6f), a * .5f, .0009f);
            t += gap * r.r(.8f, 1.2f), gap = std::max(.026f, gap * .965f);
          }
          hit(f, t, 6, .0022f), hit(f, t + .05f, 2.2f, .002f), hit(f, t + .10f, .9f, .002f);
          ringOut(w, f, panel(.75f), .9f);
          tear(w, .02f, .3f, .22f, 500, 5000, 1.4f, 330, .003f);
          puff(w, t, .002f, .04f, 60, 600, 4, .7f);
          street(w, t, .10f, 1800, .3f);
          add(w, .24f);
        }
        break;
      case SX_CASH: {  // keys, the bell, the drawer rolling out against its stop
        Wave w = len(1.35f), f(w.size(), 0.f), b_(w.size(), 0.f);
        hit(f, 0, .8f, .0006f), hit(f, .055f, 1, .0006f), hit(b_, .10f, 1, .0002f);
        ringOut(w, b_, Body{{{2093, 6, 1}, {2101, 7, .5f}, {4430, 11, .5f}, {5680, 15, .35f}, {8100, 26, .2f}}}, 1.1f);
        tear(w, .14f, .10f, .025f, 300, 3200, 1.6f, 600, .002f);
        for (float t : {.29f, .305f, .33f, .37f}) hit(f, t, 1.6f * (.40f - t) * 8, .0009f);
        ringOut(w, f, steel(1.8f), 1.3f);
        ringOut(w, f, plank(1.4f), 1.2f);
        crackle(f, .30f, .22f, 26, .35f, .0001f, .0002f);  // the change hops
        ringOut(w, f, body(20, 3100, 12500, 32, 6, .05f), .35f);
        add(w, .28f);
      } break;
      case SX_THUD:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.55f);
          thump(w, 0, 130, 50 + 4.f * v, .038f, .8f);
          strike(w, 0, meat(1 - .06f * v), 14, .0026f);
          strike(w, .001f, plank(1.6f), 11, .0020f);
          puff(w, 0, .0030f, .024f, 120, 1000, 2.0f, .5f);
          tear(w, .003f, .010f, .055f, 200, 1300, 2.6f, 420, .003f);
          thump(w, .09f + .01f * v, 120, 70, .03f, .35f);
          tear(w, .07f, .03f, .06f, 250, 1700, 1.6f, 420, .003f);
          add(w, .46f);
        }
        break;
      case SX_PUNCH:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.34f);
          puff(w, 0, .0040f, .012f, 230, 1500 + 120 * v, 4.0f, .5f);  // the flat smack of a fist, with nothing in it that rings
          puff(w, .003f, .005f, .030f, 90, 420, 3.0f, .7f);
          tear(w, .001f, .004f, .022f, 350, 2000, 5.0f, 1500, .0014f, .5f);
          tear(w, .016f, .012f, .035f, 900, 5000, 1.8f, 800, .002f);  // cloth
          add(w, .36f);
        }
        break;
      case SX_SWING:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.36f);
          Svf a, b, c;
          const float pk = .13f + .012f * v;
          float j = 0;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, x = (t - pk) / (t < pk ? .062f : .042f), e = expf(-x * x), s = expf(-.5f * x * x);
            if (i % 16 == 0) {
              a.set(260 + 520 * s, .8f), b.set(700 + 1500 * s + 90 * v, .8f), c.set(1800 + 3600 * s, .7f);
              j += (r.r(-1, 1) - j) * .25f;
            }
            const float n = nz();
            w[i] = (a.bp(n) * 1.1f + b.bp(n) * .8f * e + c.bp(n) * .22f * e * e) * e * (1 + .3f * j);
          }
          add(w, .19f);
        }
        break;
      case SX_DOOR:
        for (int v = 0; v < 4; v++) {  // a heavy door on rubber seals: the cabin air goes "pff", the weight lands softly, the latch is a dull clunk deep inside
          Wave w = len(.60f), f(w.size(), 0.f);
          const float a = .045f, h = r.r(.93f, 1.07f);
          puff(w, 0, .042f, .016f, 180, 1100, .30f);
          puff(w, a - .008f, .008f, .030f, 70, 330 * h, 4.0f, .7f);
          puff(w, a - .005f, .005f, .024f, 260, 1250 * h, 3.0f, .6f);
          hit(f, a, 1, .0022f), hit(f, a + .024f + .003f * v, .6f, .0018f);
          ringOut(w, f, body(26, 120 * h, 1900, 62, 60, .30f), 1.7f);
          tear(w, a + .012f, .010f, .022f, 500, 2300, 2.2f, 1100, .0022f);  // the latch, muffled by the lining
          puff(w, a + .02f, .02f, .060f, 90, 480, .55f, .6f);  // the car rocks and settles
          add(w, .25f);
        }
        break;
      case SX_GLASS:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.7f), f(w.size(), 0.f);
          puff(w, 0, .0003f, .012f, 900, 14000, 2.2f);
          strike(w, 0, plank(.8f), 5, .001f);
          tear(w, 0, .001f, .075f, 2200, 15500, 5.0f, 2600, .0014f);  // the pane goes
          tear(w, .05f, .05f, .22f, 3000, 15500, 2.6f, 900, .0016f);  // and pours down
          crackle(f, 0, .22f, 120, 1.0f, .00006f, .0002f, 2.0f);
          ringOut(w, f, body(40, 1500, 13500, 85, 14, 0), .30f);
          splinters(w, .02f, .5f, 40, .30f, .9f);
          splinters(w, .25f, 1.1f, 44, .15f, .7f);
          add(w, .18f);
        }
        break;
      case SX_DEBRIS:
        for (int v = 0; v < 5; v++) {
          Wave w = len(1.7f);
          for (int k = 0; k < 24; k++) {
            Wave f(w.size(), 0.f);
            const float t = 1.1f * powf(r.f(), 1.4f), a = r.r(.35f, 1) * expf(-t * 1.1f), s = r.r(.5f, 1.35f);
            const int what = (k + v) % 4;
            bounce(f, t, a * (what == 0 ? 4.f : what == 1 ? 2.4f : 5.f), what == 1 ? .0003f : .0005f * s, 1 + r.i(3), r.r(.05f, .13f));
            ringOut(w, f, what == 0 ? panel(.5f * s) : what == 1 ? steel(1.4f * s) : what == 2 ? plank(.7f * s) : stone(s), 1);
          }
          tear(w, 0, .02f, .30f, 700, 9500, 4.0f, 420, .0025f);  // grit and small stuff
          tear(w, .05f, .08f, .24f, 160, 2200, 4.5f, 75, .008f);
          if (v & 1) splinters(w, .05f, .9f, 12, .14f);
          add(w, .15f);
        }
        break;
      case SX_CRASH:
        for (int v = 0; v < 6; v++) {  // 0-1 fender benders, 2-3 proper crashes, 4-5 wrecks
          const int z = v / 2;
          const float T = .10f + .16f * z;
          Wave w = len(1.1f + .6f * z), f(w.size(), 0.f), g(w.size(), 0.f);
          thump(w, 0, 150 - 15.f * z, 58 - 6.f * z, .045f + .02f * z, 1.3f + .3f * z);
          puff(w, 0, .0008f, .026f + .014f * z, 110, 2600, 3.6f, .4f);
          puff(w, 0, .0008f, .010f, 900, 9000, 1.8f);
          hit(f, 0, 22, .0014f), hit(g, 0, 20, .0008f);
          crackle(f, .003f, T, 60 + 70 * z, 13, .0004f, .0018f, 1.8f);  // the panels fold: one big blow made of a hundred small ones
          crackle(g, .003f, T * 1.3f, 50 + 60 * z, 9, .0002f, .0007f, 1.6f);
          if (z) {  // the other end comes round
            const float t = r.r(.10f, .17f);
            hit(f, t, 20, .0014f), thump(w, t, 120, 55, .05f, .7f), puff(w, t, .001f, .03f, 140, 3400, 2.2f, .4f);
            tear(w, t, .004f, .09f, 500, 8000, 6.0f, 300, .005f, .7f);
          }
          for (int k = 0; k < 2; k++) ringOut(w, f, panel(1.2f - .4f * k), .36f);
          ringOut(w, g, body(40, 300, 8500, 55, 36, .12f), .40f);  // plastic, grille, lamps
          tear(w, 0, .006f, .13f + .08f * z, 300, 7000, 17.f, 120, .008f, .75f);        // sheet metal crumpling
          tear(w, .004f, .010f, .13f + .08f * z, 1800, 14000, 13.f, 420, .0022f);  // crunch
          if (z) {
            tear(w, .05f, .05f, .20f + .07f * z, 3200, 15000, 4.5f, 700, .0016f);  // glass across the road
            splinters(w, .03f, .7f + .2f * z, 24 + 12 * z, .75f, .85f);
            for (int k = 0; k < 3 + 2 * z; k++) {
              Wave p(w.size(), 0.f);
              bounce(p, .24f + r.r(0, .5f), 7 * r.r(.4f, 1), .0006f, 4, r.r(.08f, .15f));
              ringOut(w, p, k & 1 ? panel(.45f) : steel(1.6f), .7f);
            }
          }
          street(w, .01f, .12f + .05f * z, 2000, .25f);
          add(w, .52f + .04f * z);
        }
        break;
      case SX_BOOM:
        for (int v = 0; v < 3; v++) {
          Wave w = len(4.6f);
          shock(w, 0, .0022f, 5);
          puff(w, 0, .0004f, .030f, 500, 12000, 6.5f, .3f);
          thump(w, .001f, 88, 34, .16f, 2.2f);
          puff(w, .002f, .004f, .15f, 45, 2600, 9, .16f);
          tear(w, .004f, .01f, .30f, 60, 1500, 13, 70, .020f, .35f);  // the fireball rolls and tears
          puff(w, .06f, .05f, .55f, 40, 900, 5.5f, .26f);
          Svf l;
          l.set(150, .6f);
          float e = 1, g_ = 1;
          for (size_t i = 0; i < w.size(); i++) {  // and grumbles
            const float t = i / SR;
            if (i % 900 == 0) g_ = r.r(.25f, 1.5f);
            e += (g_ - e) * .0012f;
            w[i] += l.lp(nz()) * e * smooth(.05f, .3f, t) * expf(-t * 1.25f) * 4.5f;
          }
          street(w, .02f, .5f, 2600, 1.2f);
          tear(w, .5f, .25f, .50f, 300, 5000, 1.1f, 160, .005f);  // it rains pieces
          for (int k = 0; k < 14; k++) {
            Wave p(w.size(), 0.f);
            bounce(p, .7f + 2 * powf(r.f(), 1.3f), 5 * r.r(.3f, 1), .0008f, 3, r.r(.08f, .16f));
            ringOut(w, p, k % 3 == 0 ? panel(.6f) : k % 3 == 1 ? stone(1) : plank(.8f), .5f);
          }
          splinters(w, .4f, 2, 16, .15f);
          add(w, .50f);
        }
        break;
    }
    return out;
  }
  std::vector<Wave> all(int kind) {
    std::vector<Wave> o = build(kind);
    return o.empty() ? get(kind) : o;
  }
};

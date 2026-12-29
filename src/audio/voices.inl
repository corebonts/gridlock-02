// ---- human voices ------------------------------------------------------------
// The one thing here that is not computed: made-up words from a voice model, and screams, pain and audiences from CC0 recordings. tools/voice_bake.py puts all
// of it into one Ogg Vorbis file; the index says who is where. Every thread that needs a clip opens its own decoder, so nothing is shared or kept.
extern "C" const unsigned char gVoiceOgg[], gVoiceOggEnd[];

struct Voices {
  enum Group { shout_m, talk_m, shout_f, talk_f, police, scream_m, scream_f, ow_m, ow_f, cheer, ooh, GROUPS };
  struct Clip {
    int group, at, n;
  };
  static constexpr int RATE = 24000;

  // All clips of a group as they are in the file.
  static std::vector<Wave> read(int group) {
    static const Clip T[] = {
#define VOICE(g, at, n) {g, at, n},
#include "audio/voices_index.inc"
#undef VOICE
    };
    std::vector<Wave> out;
    int err = 0;
    stb_vorbis *v = stb_vorbis_open_memory(gVoiceOgg, (int)(gVoiceOggEnd - gVoiceOgg), &err, nullptr);
    for (const Clip &c : T)
      if (c.group == group) {
        Wave w(c.n, 0.f);  // silence should the file ever be damaged
        if (v && stb_vorbis_seek(v, c.at)) {
          float *to = w.data();
          for (int got = 0, k; got < c.n && (k = stb_vorbis_get_samples_float(v, 1, &to, c.n - got)) > 0; to += k) got += k;
        }
        out.push_back(std::move(w));
      }
    if (v) stb_vorbis_close(v);
    return out;
  }
  // To the rate of the mixer; a plain line between two samples would add a metallic edge. n: how many samples to make, starting at sample `at` of x and going
  // round if x is a loop; 0: all of it, once.
  static Wave raise(const Wave &x, float from = RATE, int at = 0, size_t n = 0) {
    enum { FINE = 256, TAPS = 16 };
    struct Table {
      float k[FINE + 1][TAPS];
      Table() {
        for (int f = 0; f <= FINE; f++)
          for (int j = 0; j < TAPS; j++) {
            const float a = PI * ((float)f / FINE + 7 - j);
            k[f][j] = (fabsf(a) < 1e-5f ? 1 : sinf(a) / a) * (.5f + .5f * cosf(a / 8.5f));
          }
      }
    };
    static const Table t;
    const double step = from / Foley::SR;
    const bool loop = n > 0;
    const int N = (int)x.size();
    Wave w(loop ? n : (size_t)(N / step), 0.f);
    for (size_t i = 0; i < w.size(); i++) {
      const double p = at + i * step;
      const int k = (int)p;
      const float f = (float)(p - k) * FINE, u = f - (int)f, *a = t.k[(int)f], *b = t.k[(int)f + 1];
      float s = 0;
      if (const int q = loop ? k % N : k; q >= 7 && q + 8 < N)
        for (int j = 0; j < TAPS; j++) s += x[q - 7 + j] * (a[j] + (b[j] - a[j]) * u);
      else
        for (int j = 0; j < TAPS; j++) {
          const int m = q - 7 + j;
          if (loop || (m >= 0 && m < N)) s += x[(m + N) % N] * (a[j] + (b[j] - a[j]) * u);
        }
      w[i] = s;
    }
    return w;
  }
  // The variants of a one-shot, the low voices first and then as many high ones; empty if it is not a human sound.
  static std::vector<Wave> bank(int sfx) {
    std::vector<Wave> out;
    auto put = [&](int group, float street) {  // street: the walls answer, or a voice from a studio floats in front of the city
      for (const Wave &w : read(group)) {
        Wave x = raise(w);
        if (street > 0) {
          x.resize(x.size() + (size_t)(.22f * Foley::SR), 0.f);
          Foley::room(x, street);
        }
        float m = 0;
        for (float v : x) m = std::max(m, fabsf(v));
        if (m > .95f)
          for (float &v : x) v *= .95f / m;
        out.push_back(std::move(x));
      }
    };
    switch (sfx) {
      case SX_SHOUT: put(shout_m, .12f), put(shout_f, .12f); break;
      case SX_SCREAM: put(scream_m, .16f), put(scream_f, .16f); break;
      case SX_OW: put(ow_m, .09f), put(ow_f, .09f); break;
      case SX_CHEER: put(cheer, 0); break;
      case SX_OOH: put(ooh, 0); break;
    }
    return out;
  }
};

#pragma once
// ============================================================================
//  THE MAPS OF THE METRO that people read: the map of the whole network and the diagram of one line.
//  Both are painted from metro::map(), so a new stop, a new name, another colour or a line that opens (builtDefs) shows everywhere at once: on the walls,
//  the stands and the booths of all stations, and in the trains. Nobody else paints a map; who wants one takes its uv from `metroMaps`.
//  metroOnMap() and metroOnStrip() tell where a stop lies on them, for the "you are here".
// ============================================================================
struct MetroMaps {
  static constexpr int W = 900, H = 1440, SW = 1536, SH = 192;  // pixels of the map and of a diagram
  vec4 net;                                                    // the whole network, W : H
  std::vector<vec4> strip;                                     // by line, SW : SH; empty for one that is not open
};
inline MetroMaps metroMaps;

inline unsigned metroPale(unsigned c, unsigned paper, float u) {  // a printed colour, faded towards the paper
  unsigned o = 0;
  for (int k = 0; k < 24; k += 8) o |= (unsigned)lerp((float)(c >> k & 255), (float)(paper >> k & 255), u) << k;
  return o;
}
inline bool metroOpen(int line) {  // whether trains run on it
  for (const metro::BuiltDef &b : metro::builtDefs())
    if (b.line == line) return metro::lineDefs()[line].form != metro::WALK;
  return false;
}
inline bool metroOpen(const metro::Stop &q) {
  if (q.def->flags & metro::ST_CLOSED) return false;
  for (const metro::BuiltDef &b : metro::builtDefs())
    if (b.line == q.def->line && q.s > b.s0 && q.s < b.s1) return true;
  return false;
}
inline std::vector<int> metroStops(int line) {  // those where trains call, from the first to the last
  std::vector<int> v;
  const auto &all = metro::map().stop;
  for (size_t i = 0; i < all.size(); i++)
    if (all[i].def->line == line && metroOpen(all[i])) v.push_back((int)i);
  std::sort(v.begin(), v.end(), [&](int x, int y) { return all[x].s < all[y].s; });
  return v;
}
inline void metroBullet(Paint &p, const metro::LineDef &l, float x, float y, float r, bool open = true) {
  p.disc(l.col, x, y, r);
  if (!open) p.disc(0xf2efe4, x, y, r * .8f);
  p.text(l.letter, F_HELV, r * 1.45f, x, y, open ? 0xffffff : l.col);
}
// ---- the map of the network ----
inline vec2 metroOnMap(float x, float z) { return {34 + (x + 560) * .284f, 1262 - (z + 2360) * .262f}; }  // in pixels, y up
inline vec2 metroOnMap(int stop) {
  const vec2 q = metroOnMap(metro::stopDefs()[stop].at.x, metro::stopDefs()[stop].at.y);
  return {q.x / MetroMaps::W, q.y / MetroMaps::H};
}
inline void paintMetroMap(Paint &p) {
  const metro::Map &M = metro::map();
  auto on = [](float x, float z) { return metroOnMap(x, z); };
  p.all(0xf2efe4);
  p.fill(0xbcd3de, 20, 20, 860, 1290);
  std::vector<vec2> land, jersey{{20, 1310}};
  for (float z = -2460; z <= 2360; z += 40) land.push_back({on(westShoreX(z), z).x, clampf(on(0, z).y, 20, 1310)});
  for (float z = -2460; z <= 2360; z += 40) jersey.push_back({clampf(on(njShoreX(z), z).x, 20, 880), clampf(on(0, z).y, 20, 1310)});
  jersey.push_back({20, 20});
  for (float z = 2360; z >= -2460; z -= 40) land.push_back({on(eastShoreX(z), z).x, clampf(on(0, z).y, 20, 1310)});
  p.poly(0xe3ddcc, jersey);
  p.poly(0xebe5d5, land);
  for (float x : {avX(A11), avX(A10), avX(A9), avX(A8), avX(A7), avX(A6), avX(A5)}) {  // a hint of the avenues and the wide streets
    const vec2 q0 = on(x, -2000), q1 = on(x, 1900);
    p.line(0xdcd5c3, q0.x, q0.y, q1.x, q1.y, 3);
  }
  for (float z : {-1664.f, -836.f, 380.f, 988.f, 1640.f}) {
    const vec2 q0 = on(westShoreX(z) + 40, z), q1 = on(eastShoreX(z) - 40, z);
    p.line(0xdcd5c3, q0.x, q0.y, q1.x, q1.y, 3);
  }
  const vec2 pk0 = on(avX(A8), -912), pk1 = on(avX(A8) + 528, -1420);
  p.fill(0xbfd4a4, pk0.x, pk0.y, pk1.x - pk0.x, pk1.y - pk0.y);
  p.text("CENTRAL PARK", F_HELV, 15, (pk0.x + pk1.x) / 2, pk0.y + 24, 0x5f7d48, pk1.x - pk0.x - 8);
  const vec2 hud = on(-560, 1500);
  p.text("HUDSON", F_COPPER, 26, hud.x + 46, hud.y, 0x7fa3b4, 120);
  p.text("RIVER", F_COPPER, 26, hud.x + 46, hud.y - 30, 0x7fa3b4, 120);
  // the lines: closed ones first and thin, so that the others lie on top
  for (bool open : {false, true})
    for (const metro::Line &l : M.line) {
      if (l.def->form == metro::WALK || metroOpen((int)(&l - &M.line[0])) != open) continue;
      for (int pass = open ? 0 : 1; pass < 2; pass++) {
        float gone = 0;
        for (size_t i = 1; i < l.p.size(); i++) {
          const vec2 q0 = on(l.p[i - 1].x, l.p[i - 1].z), q1 = on(l.p[i].x, l.p[i].z);
          const float L = hypotf(q1.x - q0.x, q1.y - q0.y);
          if (open) {
            p.line(pass ? l.def->col : 0xf8f5ea, q0.x, q0.y, q1.x, q1.y, pass ? 14 : 21);
            p.disc(pass ? l.def->col : 0xf8f5ea, q1.x, q1.y, pass ? 7 : 10.5f);
          } else
            for (float u = 0; u < L; u += 4, gone += 4)
              if (fmodf(gone, 24) < 14) p.line(metroPale(l.def->col, 0xebe5d5, .35f), lerp(q0.x, q1.x, u / L), lerp(q0.y, q1.y, u / L), lerp(q0.x, q1.x, std::min(1.f, (u + 4.5f) / L)), lerp(q0.y, q1.y, std::min(1.f, (u + 4.5f) / L)), 7);
        }
      }
    }
  for (size_t i = 0; i < M.stop.size(); i++)  // where one changes from one to another
    for (size_t j = 0; j < i; j++)
      if (const auto &a = *M.stop[i].def, &b = *M.stop[j].def; a.hub == b.hub) {
        const vec2 q0 = on(a.at.x, a.at.y), q1 = on(b.at.x, b.at.y);
        p.line(0x141414, q0.x, q0.y, q1.x, q1.y, 9);
      }
  for (const metro::Stop &t : M.stop) {
    const metro::StopDef &d = *t.def;
    if (d.flags & metro::ST_CLOSED) continue;
    const vec2 q = on(d.at.x, d.at.y);
    const bool open = metroOpen(t);
    p.disc(open ? 0x141414 : 0x8d897d, q.x, q.y, open ? 11 : 8);
    p.disc(0xffffff, q.x, q.y, open ? 7 : 5);
    bool named = false;  // two stops of one name that hang together need it once
    for (const metro::Stop &o : M.stop) named |= &o < &t && o.def->hub == d.hub && !strcmp(o.def->name, d.name);
    if (named) continue;
    const unsigned ink = open ? 0x141414 : 0x8d897d;
    if (d.line == metro::LN_B) {
      p.text(d.name, F_HELV, 23, q.x, q.y - 28, ink, 150);
      p.text(d.sub, F_HELV, 11, q.x, q.y - 47, ink, 130);
    } else {
      const bool right = d.line == metro::LN_C;
      const float x = q.x + (right ? 20 : -20);
      p.text(d.name, F_HELV, 25, x, q.y + 7, ink, 190, right ? -1 : 1);
      p.text(d.sub, F_HELV, 12, x, q.y - 14, ink, 180, right ? -1 : 1);
    }
  }
  p.frame(0x141414, 18, 4);
  p.fill(0x141414, 0, 1320, 900, 120);
  p.text("THE METRO", F_HELV, 70, 34, 1380, 0xffffff, 480, -1);
  p.text("FALL 2002", F_HELV, 24, 866, 1380, 0xd8d8d4, 200, 1);
  float y = 40.f;
  for (int k = (int)M.line.size() - 1; k >= 0; k--) {  // what the colours mean
    const metro::LineDef &l = *M.line[k].def;
    if (l.form == metro::WALK) continue;
    if (y == 40.f) p.fill(0xf8f5ea, 600, 32, 272, 176);
    const bool open = metroOpen(k);
    metroBullet(p, l, 632, y + 24, 19, open);
    p.text(l.name, F_HELV, 19, 662, y + (open ? 24 : 32), 0x141414, 204, -1);
    if (!open) p.text("opening soon", F_HELV, 14, 662, y + 11, 0x8d897d, 200, -1);
    y += 54;
  }
}
// ---- the diagram of a line ----
inline float metroOnStrip(size_t i, size_t n) { return (230 + 1200 * (n > 1 ? (float)i / (n - 1) : .5f)) / MetroMaps::SW; }  // across, of the i-th of n stops
inline float metroOnStrip(int stop) {
  const auto v = metroStops(metro::stopDefs()[stop].line);
  for (size_t i = 0; i < v.size(); i++)
    if (v[i] == stop) return metroOnStrip(i, v.size());
  return -1;
}
inline void paintMetroStrip(Paint &p, int line) {
  const metro::LineDef &l = metro::lineDefs()[line];
  const auto v = metroStops(line);
  p.all(0xf4f1e6);
  p.fill(l.col, 0, 0, 1536, 10);
  p.fill(l.col, 0, 182, 1536, 10);
  metroBullet(p, l, 78, 104, 54);
  p.text(l.name, F_HELV, 19, 78, 28, 0x141414, 148);
  if (v.empty()) return;
  const float x0 = metroOnStrip(0, v.size()) * 1536, x1 = metroOnStrip(v.size() - 1, v.size()) * 1536, wide = std::min(260.f, 1200.f / std::max<size_t>(1, v.size() - 1) - 8);
  p.fill(l.col, x0, 110, x1 - x0, 18);
  for (size_t i = 0; i < v.size(); i++) {
    const metro::StopDef &d = metro::stopDefs()[v[i]];
    const float x = metroOnStrip(i, v.size()) * 1536;
    p.disc(0x141414, x, 119, 19);
    p.disc(0xffffff, x, 119, 12);
    p.text(d.name, F_HELV, 31, x, 76, 0x141414, wide);
    p.text(d.sub, F_HELV, 13, x, 50, 0x55524a, wide);
    float u = x + 32;
    for (size_t j = 0; j < metro::stopDefs().size(); j++)  // what one can change to
      if (const metro::StopDef &o = metro::stopDefs()[j]; o.hub == d.hub && o.line != line) {
        metroBullet(p, metro::lineDefs()[o.line], u + (i + 1 == v.size() ? -64 : 0), 156, 15, metroOpen(metro::map().stop[j]));
        u += 36;
      }
  }
}
inline void paintMetroMaps() {
  metroMaps.net = gAtlas.add(MetroMaps::W, MetroMaps::H, [](Paint &p) { paintMetroMap(p); });
  metroMaps.strip.assign(metro::lineDefs().size(), {});
  for (size_t i = 0; i < metroMaps.strip.size(); i++)
    if (metroOpen((int)i)) metroMaps.strip[i] = gAtlas.add(MetroMaps::SW, MetroMaps::SH, [&](Paint &p) { paintMetroStrip(p, (int)i); });
}

#include "world/kit.h"

namespace gridlock_kit_impl {
void Kit::airfield(int i, bool fine) {
  MB m = mb();
  vec3 o = AIRFIELD[i];
  float side = i ? -1.f : 1.f;
  float shore = (i ? AIRPORT_RD : SHORE_W) - o.x;
  auto block = [&](vec3 c, vec3 h, unsigned color, int mat, bool solid, float rough = .76f, float param = 0.f) {
    m.st = S(color, (Mat)mat, rough, 0.f, param);
    m.box(o + c, h, c.y - h.y < .2f ? 4 : 0);  // what stands on the ground has no underside to fight with the slab's
    if (fine && solid) solidBox(o + c - h, o + c + h, mat == M_ASPHALT ? SF_ASPHALT : SF_CONCRETE);
  };
  auto glowBox = [&](vec3 c, vec3 h, unsigned color, float emis = .9f) {
    m.st = S(color, M_GLOW, .45f, emis);
    m.box(o + c, h, c.y - h.y < .2f ? 4 : 0);  // what stands on the ground has no underside to fight with the slab's
  };
  auto slopedQuad = [&](vec3 a, vec3 b, vec3 c_, vec3 d, unsigned color, int mat, float rough = .55f, float param = .4f) {
    m.st = S(color, (Mat)mat, rough, 0.f, param);
    m.quad(o + a, o + b, o + c_, o + d);
  };

  // ---- 1. Main Runway Deck & Expanded Apron ----
  block({0, -6, 0}, {42, 6, 180}, 0x454547, M_ASPHALT, true, .88f);
  block({(shore + 42) / 2, -6.004f, 0}, {(fabsf(shore) - 42) / 2 - .004f, 6, 6}, 0x787777, M_STONE, true, .86f);

  if (!i) {
    // Hudson Municipal: expanded east pier aprons north & south of skate plaza + connecting collar
    block({60, -6, -100.5f}, {18, 6, 54.5f}, 0x525254, M_ASPHALT, true, .86f);
    block({60, -6, 82.5f}, {18, 6, 72.5f}, 0x525254, M_ASPHALT, true, .86f);
    block({46, -6, -18.f}, {4, 6, 28.f}, 0x525254, M_ASPHALT, true, .86f);
    // Concrete pier edge coping & timber pilings along river edges
    if (fine) {
      for (int j = -17; j <= 17; j += 2) {
        vec3 p = o + vec3{-42.2f, -4.5f, j * 10.f};
        m.st = S(0x4a3d32, M_WOOD, .92f);
        m.cyl(p + vec3{0, -1.5f, 0}, p + vec3{0, 4.9f, 0}, .28f, .24f, 6);
        if (j % 4 == 0) {
          m.st = S(0xb83024, M_METAL, .48f);
          m.cyl(o + vec3{-41.5f, 0, j * 10.f}, o + vec3{-41.5f, .62f, j * 10.f}, .14f, .12f, 6);
        }
      }
      for (int j = -3; j <= 3; j++) {
        for (float endZ : {-180.2f, 180.2f}) {
          vec3 p = o + vec3{j * 12.f, -6.f, endZ};
          m.st = S(0x4a3d32, M_WOOD, .92f);
          m.cyl(p, p + vec3{0, 6.2f, 0}, .26f, .22f, 6);
        }
      }
      // East apron outer pilings
      for (int z = -150; z <= 150; z += 18) {
        if (z > -48 && z < 12) continue;
        vec3 p = o + vec3{78.2f, -6.f, (float)z};
        m.st = S(0x4a3d32, M_WOOD, .92f);
        m.cyl(p, p + vec3{0, 6.25f, 0}, .26f, .22f, 6);
      }
      // West Hudson quay mooring cleats & rubber fenders + pier-head navigation beacons
      indQuayEdge(o + vec3{-41.5f, 0, -168.f}, o + vec3{-41.5f, 0, 168.f}, o.y, true, false);
      // Executive seaplane / harbor boat floating dock off the south-east apron (walkable gangway!)
      const float dockY = -1.25f;
      m.st = S(0x7c6448, M_WOOD, .88f);
      m.bbox({o.x + 56.f, dockY - .35f, o.z + 159.f}, {o.x + 76.f, dockY, o.z + 165.f}, 4);
      solidBox({o.x + 56.f, RIVERBED, o.z + 159.f}, {o.x + 76.f, dockY, o.z + 165.f}, SF_WOOD);
      slope(o + vec3{66.f, 0, 155.f}, {o.x + 66.f, dockY, o.z + 160.f}, 2.0f, .4f, .02f, SF_WOOD);
      m.quad({o.x + 64.f, o.y + .02f, o.z + 155.f}, {o.x + 68.f, o.y + .02f, o.z + 155.f}, {o.x + 68.f, dockY + .02f, o.z + 160.f},
             {o.x + 64.f, dockY + .02f, o.z + 160.f});
      // Causeway 12th Ave arrival gateway gantry near SHORE_W
      float gx = shore - 10.f;
      for (float gz : {-6.2f, 6.2f}) block({gx, 2.8f, gz}, {.32f, 2.8f, .32f}, 0x2c363e, M_METAL, true, .48f);
      block({gx, 5.85f, 0}, {.45f, .45f, 6.8f}, 0x243442, M_METAL, true, .45f);
      sign(o + vec3{gx + .48f, 5.15f, 5.2f}, {0, 0, -10.4f}, {0, 1.45f, 0}, tAirfield[0], .36f);
      // High-mast apron floodlights
      indHighMastLight(o + vec3{74.5f, 0, -54.f}, 14.5f, true, true);
      indHighMastLight(o + vec3{74.5f, 0, 54.f}, 14.5f, true, true);
    }
    // Corner harbor beacons on the river-facing pier corners (NW green, SW red)
    indHarborBeacon(o + vec3{-37.5f, 0, -173.f}, false, false);
    indHarborBeacon(o + vec3{-37.5f, 0, 173.f}, true, false);
  } else {
    // Palisade Airfield: wide west FBO & hangar apron + service road collar + landside visitor parking
    block({-69, -6, 0}, {27, 6, 165}, 0x525254, M_ASPHALT, true, .86f);
    // Landside visitor & crew parking lot beside the entrance road (x = +122..+178, z = +12..+54)
    block({150.f, .02f, 33.f}, {28.f, .02f, 21.f}, 0x48484c, M_ASPHALT, false, .9f);
    block({150.f, .02f, 8.f}, {7.f, .02f, 4.f}, 0x48484c, M_ASPHALT, false, .9f);
    // Access gatehouse & welcome gantry near Airport Rd entrance
    if (fine) {
      float gx = shore - 14.f;
      block({gx, 1.6f, -8.5f}, {2.2f, 1.6f, 1.8f}, 0xc8c0ae, M_STONE, true, .82f);
      block({gx, 3.35f, -8.5f}, {2.6f, .18f, 2.2f}, 0x2c3a48, M_METAL, true, .45f);
      block({gx, 1.8f, -6.65f}, {1.3f, .65f, .08f}, 0x3b5868, M_PANE, false, .12f);
      // Overhead arrival portal gantry over access road
      for (float gz : {-6.8f, 6.8f}) block({gx + 5.f, 2.8f, gz}, {.32f, 2.8f, .32f}, 0x2c363e, M_METAL, true, .48f);
      block({gx + 5.f, 5.85f, 0}, {.45f, .45f, 7.4f}, 0x1b3048, M_METAL, true, .45f);
      sign(o + vec3{gx + 5.48f, 5.15f, 5.6f}, {0, 0, -11.2f}, {0, 1.55f, 0}, tAirfield[1], .38f);
      // Painted parking stalls, limestone curbs, lamp posts & shuttle shelter in visitor lot
      block({150.f, .14f, 12.f}, {28.2f, .14f, .35f}, 0xb4ac9c, M_STONE, true, .85f);
      block({150.f, .14f, 54.f}, {28.2f, .14f, .35f}, 0xb4ac9c, M_STONE, true, .85f);
      block({122.f, .14f, 33.f}, {.35f, .14f, 21.f}, 0xb4ac9c, M_STONE, true, .85f);
      block({178.f, .14f, 33.f}, {.35f, .14f, 21.f}, 0xb4ac9c, M_STONE, true, .85f);
      for (float px = 128.f; px <= 172.f; px += 3.6f) {
        block({px, .055f, 20.f}, {.09f, .012f, 3.3f}, 0xf0ece0, M_PLAIN, false);
        block({px, .055f, 44.f}, {.09f, .012f, 3.3f}, 0xf0ece0, M_PLAIN, false);
      }
      prop(PR_SHELTER, o + vec3{138.f, .04f, 14.5f}, -PI / 2);
      prop(PR_LAMP, o + vec3{130.f, .04f, 33.f}, 0);
      prop(PR_LAMP, o + vec3{170.f, .04f, 33.f}, PI);
      prop(PR_SAWHORSE, o + vec3{gx - 3.6f, 0, -7.2f}, .2f);
      prop(PR_CONE, o + vec3{gx + 3.2f, 0, -7.0f});
      prop(PR_CONE, o + vec3{gx + 3.2f, 0, 7.0f});
      // Breakable chain-link perimeter fence along outer west, north & south apron edges
      fence(o + vec3{-95.2f, 0, -162.f}, o + vec3{-95.2f, 0, 162.f}, 2.5f);
      fence(o + vec3{-95.2f, 0, -164.2f}, o + vec3{-44.f, 0, -164.2f}, 2.5f);
      fence(o + vec3{-95.2f, 0, 164.2f}, o + vec3{-44.f, 0, 164.2f}, 2.5f);
      // ARFF Crash-Fire-Rescue station bay between ATC tower (z=16) and Hangar 2 (z=68)
      block({-65.f, 2.7f, 36.f}, {7.5f, 2.7f, 6.2f}, 0x923a2c, M_BRICK, true, .9f);
      block({-65.f, 5.55f, 36.f}, {7.8f, .22f, 6.5f}, 0xc8bfa8, M_STONE, true, .82f);
      docks(o + vec3{-57.45f, 0, 31.f}, {0, 0, 1}, {1, 0, 0}, 10.f, 2, 4.0f, 3.9f, 3);
      glowBox({-57.4f, 4.8f, 36.f}, {.12f, .18f, .6f}, 0xff2818, .92f);
      // High-mast west apron floodlights
      indHighMastLight(o + vec3{-88.f, 0, -42.f}, 15.f, true, true);
      indHighMastLight(o + vec3{-88.f, 0, 96.f}, 15.f, true, true);
    }
  }

  // ---- 2. Runway Markings, Numbers (18 / 36), PAPI Lights & Taxiways ----
  for (float a : {-1.f, 1.f}) {
    // Runway edge stripes & threshold piano keys
    block({a * 22.5f, .012f, 0}, {.22f, .01f, 178}, 0xeee9da, M_PLAIN, false);
    for (int j = -4; j <= 4; j++) block({j * 4.f, .012f, a * 163}, {1.f, .01f, 7.f}, 0xe4e1dc, M_PLAIN, false);
    // Aiming point bars (twin wide white rectangles)
    block({a * 9.5f, .012f, 126.f}, {1.8f, .01f, 9.5f}, 0xe4e1dc, M_PLAIN, false);
    block({a * 9.5f, .012f, -126.f}, {1.8f, .01f, 9.5f}, 0xe4e1dc, M_PLAIN, false);
    // Runway edge lights (11 glowing fixtures per side; 4 point lights per side = 8 total to preserve budget for apron high-masts)
    for (int j = -5; j <= 5; j++) {
      vec3 p = o + vec3{a * 24.5f, .18f, j * 34.f};
      unsigned lc = (j == -5 || j == 5) ? 0x58e86a : 0xffda86;
      glowBox({a * 24.5f, .18f, j * 34.f}, {.18f, .18f, .18f}, lc, .95f);
      if (fine && (j == -5 || j == -2 || j == 2 || j == 5)) extWarmLight(p, 8.5f);
    }
    // Rubber tire touchdown skid marks & blast-pad yellow chevrons
    block({a * 5.2f, .011f, 118.f}, {2.4f, .006f, 15.f}, 0x262628, M_ASPHALT, false, .96f);
    block({a * 5.2f, .011f, -118.f}, {2.4f, .006f, 15.f}, 0x262628, M_ASPHALT, false, .96f);
    block({a * 11.f, .012f, 175.5f}, {6.f, .008f, .45f}, 0xe6b420, M_PLAIN, false);
    block({a * 11.f, .012f, -175.5f}, {6.f, .008f, .45f}, 0xe6b420, M_PLAIN, false);
  }
  // Centerline dashes
  for (int j = -9; j <= 9; j++) block({0, .012f, j * 15.f}, {.34f, .01f, 4.5f}, 0xf2f0ea, M_PLAIN, false);
  // Low-profile ALS threshold green/white light bars flush outside ±175m clear zone
  for (float endZ : {-178.5f, 178.5f})
    for (int k = -3; k <= 3; k++) glowBox({k * 5.f, .12f, endZ}, {.35f, .10f, .20f}, endZ > 0 ? 0x4ef068 : 0xff4030, .95f);

  if (fine) {
    // Runway designation numbers: "36" at south end (z=+146) and "18" at north end (z=-146)
    auto seg = [&](float x, float z, float hx, float hz) { block({x, .013f, z}, {hx, .008f, hz}, 0xeceae2, M_PLAIN, false); };
    // South end "36" (readable approaching north -z)
    seg(-3.2f, 143.2f, 1.9f, .35f);
    seg(-3.2f, 146.0f, 1.7f, .35f);
    seg(-3.2f, 148.8f, 1.9f, .35f);
    seg(-1.5f, 146.0f, .38f, 3.1f);
    seg(3.2f, 143.2f, 1.9f, .35f);
    seg(3.2f, 146.0f, 1.9f, .35f);
    seg(3.2f, 148.8f, 1.9f, .35f);
    seg(1.5f, 146.0f, .38f, 3.1f);
    seg(4.9f, 147.4f, .38f, 1.7f);
    // North end "18" (readable approaching south +z)
    seg(-2.4f, -146.0f, .42f, 3.1f);
    seg(2.8f, -143.2f, 1.9f, .35f);
    seg(2.8f, -146.0f, 1.9f, .35f);
    seg(2.8f, -148.8f, 1.9f, .35f);
    seg(1.1f, -146.0f, .38f, 3.1f);
    seg(4.5f, -146.0f, .38f, 3.1f);

    // PAPI (Precision Approach Path Indicator) 4-box light bars beside both runway ends
    for (float endZ : {-140.f, 140.f}) {
      for (int k = 0; k < 4; k++) {
        float px = -side * (25.2f + k * 1.45f);
        block({px, .28f, endZ}, {.42f, .24f, .32f}, 0x262a2e, M_METAL, false, .5f);
        glowBox({px, .32f, endZ + (endZ > 0 ? .33f : -.33f)}, {.30f, .14f, .04f}, k < 2 ? 0xffffff : 0xff3020, .95f);
      }
    }

    // Yellow taxiway apron centerline, blue edge reflectors & hold-short markings on the apron side
    block({side * 38.f, .014f, -92.f}, {.16f, .01f, 54.f}, 0xeeb624, M_PLAIN, false);
    block({side * 38.f, .014f, 76.f}, {.16f, .01f, 68.f}, 0xeeb624, M_PLAIN, false);
    for (int z = -140; z <= 140; z += 28) {
      if (z > -44 && z < 16) continue;
      glowBox({side * 41.2f, .16f, (float)z}, {.12f, .14f, .12f}, 0x2e8eff, .92f);
    }
    // Lead-in spurs from runway edge to apron taxiway
    for (float tz : {-132.f, -54.f, 22.f, 136.f}) {
      block({side * 31.f, .014f, tz}, {7.2f, .01f, .16f}, 0xeeb624, M_PLAIN, false);
      // Hold-short double yellow bars at x = side * 26.5
      block({side * 26.5f, .015f, tz}, {.14f, .01f, 3.2f}, 0xf2c028, M_PLAIN, false);
      block({side * 27.1f, .015f, tz}, {.14f, .01f, 3.2f}, 0xf2c028, M_PLAIN, false);
    }
    // ILS Localizer antenna array off the north runway shoulder (clear of runway ±21m)
    const float ilx = -side * 32.5f;
    block({ilx, .75f, -168.f}, {4.2f, .12f, .25f}, 0xc83024, M_METAL, false, .5f);
    for (int k = -2; k <= 2; k++) block({ilx + k * 1.7f, .75f, -168.f}, {.10f, .75f, .10f}, 0xeceae2, M_METAL, false, .5f);
  }

  // Aircraft stand bays (with yellow painted T-stop lines)
  for (int bay = 0; bay < 3; bay++) {
    vec3 stand = aircraftStand(i, bay) - o;
    for (float a : {-1.f, 1.f}) block(stand + vec3{a * 6.6f, .016f, 0}, {.09f, .01f, 10}, 0xf3bd32, M_PLAIN, false);
    block(stand + vec3{0, .016f, 10}, {6.7f, .01f, .09f}, 0xf3bd32, M_PLAIN, false);
    if (fine) {
      block(stand + vec3{0, .016f, 0}, {.12f, .01f, 6.f}, 0xf3bd32, M_PLAIN, false);
      block(stand + vec3{0, .016f, -5.8f}, {1.6f, .01f, .14f}, 0xf3bd32, M_PLAIN, false);
    }
  }

  helipad(helipadSpot(i), 6.2f, fine);

  // ---- 3. Architectural Hangars (Open Recessed Bays, Arched & Gable Roofs) ----
  const float hx = side * (i ? 66.f : 60.f);
  const float h1z = i ? -76.f : -92.f;
  const float h2z = i ? 68.f : 82.f;
  const unsigned h1Wall = i ? 0x6f7570 : 0x8e402e;
  const unsigned h2Wall = i ? 0x626b68 : 0x54626c;

  // Hangar 1: Classic Arch-Roof / Barrel-Vault Municipal Hangar (24m deep x 34m wide)
  {
    const float hw = 12.f, hd = 17.f, wallH = 6.2f;
    // Interior concrete slab slightly raised
    block({hx, .04f, h1z}, {hw - .2f, .04f, hd - .2f}, 0x8b8a84, M_STONE, false, .9f);
    // Back wall & side walls (open front facing runway!)
    block({hx + side * (hw - .45f), wallH * .5f - .004f, h1z}, {.45f, wallH * .5f - .004f, hd}, h1Wall, M_BRICK, true, .9f);  // the side walls cap the corners
    for (float a : {-1.f, 1.f}) {
      block({hx, wallH * .5f, h1z + a * (hd - .45f)}, {hw, wallH * .5f, .45f}, h1Wall, M_BRICK, true, .9f);
      // Indiana limestone pilasters & base plinth
      block({hx - side * (hw - .55f), wallH * .5f, h1z + a * (hd - .55f)}, {.65f, wallH * .5f + .05f, .65f}, 0xc8bfa8, M_STONE, false, .82f);
      // Sliding steel hangar pocket doors parked partly open on each side
      block({hx - side * (hw - .3f), 2.85f, h1z + a * (hd - 4.4f)}, {.22f, 2.85f, 3.8f}, 0x485660, M_METAL, true, .48f, .45f);
    }
    // Front fascia header beam above the 5.6m door opening (sealed flush to wallH)
    block({hx - side * (hw - .35f), 5.95f, h1z}, {.45f, .35f, hd + .1f}, 0xc8bfa8, M_STONE, true, .82f);
    // Segmented curved barrel-vault roof starting FLUSH on top of the side walls (zero gap!)
    const int NSEG = 8;
    const float archR = 4.2f;
    const float frontX = hx - side * (hw - .38f), backX = hx + side * (hw - .38f);
    for (int s = 0; s < NSEG; s++) {
      float a0 = PI * s / NSEG, a1 = PI * (s + 1) / NSEG;
      float z0 = h1z - cosf(a0) * (hd + .35f), y0 = wallH - .06f + sinf(a0) * archR;
      float z1 = h1z - cosf(a1) * (hd + .35f), y1 = wallH - .06f + sinf(a1) * archR;
      float x0 = hx - hw - .45f, x1 = hx + hw + .45f;
      // Roof exterior & interior underside (so inside the open hangar looks solid!)
      slopedQuad({x0, y0, z0}, {x1, y0, z0}, {x1, y1, z1}, {x0, y1, z1}, (s & 1) ? 0x5c6468 : 0x687074, M_METAL, .58f, .4f);
      slopedQuad({x0, y1 - .08f, z1}, {x1, y1 - .08f, z1}, {x1, y0 - .08f, z0}, {x0, y0 - .08f, z0}, 0x363b40, M_METAL, .78f, .2f);
      // Exact front & back curved arch tympanum quads (both faces, zero holes under the arch!)
      float tz0 = h1z - cosf(a0) * hd, tz1 = h1z - cosf(a1) * hd;
      float ty0 = wallH - .08f + sinf(a0) * archR, ty1 = wallH - .08f + sinf(a1) * archR;
      float baseY = wallH - .08f;
      for (float fx : {frontX, backX}) {
        slopedQuad({fx, baseY, tz0}, {fx, baseY, tz1}, {fx, ty1, tz1}, {fx, ty0, tz0}, 0x3b4852, M_METAL, .56f, .35f);
        slopedQuad({fx, ty0, tz0}, {fx, ty1, tz1}, {fx, baseY, tz1}, {fx, baseY, tz0}, 0x323a42, M_METAL, .72f, .25f);
      }
    }
    // Fascia sign mounted cleanly on the front arch tympanum
    sign(o + vec3{hx - side * (hw + .12f), wallH + .35f, h1z - side * 7.5f}, {0, 0, side * 15.f}, {0, 2.2f, 0}, tAirHangar[0], .26f);
    // Stepped colliders for the barrel-vault roof + interior furniture & oil drums
    if (fine) {
      solidBox(o + vec3{hx - hw - .3f, wallH, h1z - hd}, o + vec3{hx + hw + .3f, wallH + 1.6f, h1z + hd}, SF_METAL);
      solidBox(o + vec3{hx - hw - .3f, wallH + 1.6f, h1z - hd * .82f}, o + vec3{hx + hw + .3f, wallH + 3.1f, h1z + hd * .82f}, SF_METAL);
      solidBox(o + vec3{hx - hw - .3f, wallH + 3.1f, h1z - hd * .52f}, o + vec3{hx + hw + .3f, wallH + archR, h1z + hd * .52f}, SF_METAL);
      for (float dz : {-8.f, 0.f, 8.f}) {
        glowBox({hx, wallH + 1.8f, h1z + dz}, {.45f, .12f, 1.2f}, 0xffe098, .92f);
      }
      extWarmLight(o + vec3{hx - side * 2.f, wallH + .6f, h1z}, 16.f);
      extWarmLight(o + vec3{hx - side * 15.f, 6.5f, h1z}, 18.f);
      // Workbench & red tool chest along back wall (solid)
      block({hx + side * 9.5f, .52f, h1z - 5.f}, {1.0f, .52f, 3.2f}, 0x6b4b32, M_WOOD, true, .85f);
      block({hx + side * 9.8f, .72f, h1z + 2.f}, {.6f, .72f, 1.1f}, 0xa82420, M_METAL, true, .38f);
      // Stacked blue/yellow aviation oil drums (solid)
      for (int d = 0; d < 4; d++) {
        vec3 dp = o + vec3{hx + side * 8.8f, 0, h1z + 8.f + d * 1.15f};
        m.st = S((d & 1) ? 0x1e4a7a : 0xd8a020, M_METAL, .45f);
        m.cyl(dp, dp + vec3{0, .92f, 0}, .30f, .30f, 8);
      }
      solidBox(o + vec3{hx + side * 8.8f - .35f, 0, h1z + 7.65f}, o + vec3{hx + side * 8.8f + .35f, .95f, h1z + 11.8f}, SF_METAL);
      // Breakable safety cones flanking Hangar 1 entrance
      prop(PR_CONE, o + vec3{hx - side * (hw + 1.4f), 0, h1z - hd + 1.2f});
      prop(PR_CONE, o + vec3{hx - side * (hw + 1.4f), 0, h1z + hd - 1.2f});
    }
  }

  // Hangar 2: Steel-Truss Gable Maintenance & Flight School Hangar (22m deep x 32m wide)
  {
    const float hw = 11.f, hd = 16.f, wallH = 6.0f;
    block({hx, .04f, h2z}, {hw - .2f, .04f, hd - .2f}, 0x868680, M_STONE, false, .9f);
    // Lower brick/concrete dado + upper corrugated metal walls
    block({hx + side * (hw - .4f), wallH * .5f, h2z}, {.4f, wallH * .5f, hd}, h2Wall, M_METAL, true, .56f, .35f);
    for (float a : {-1.f, 1.f}) {
      block({hx, 1.2f, h2z + a * (hd - .4f)}, {hw, 1.2f, .42f}, 0x7c766c, M_STONE, true, .86f);
      block({hx, 3.6f, h2z + a * (hd - .4f)}, {hw, 2.4f, .4f}, h2Wall, M_METAL, true, .56f, .35f);
      // Partly open bi-fold hangar doors
      block({hx - side * (hw - .3f), 2.8f, h2z + a * (hd - 4.2f)}, {.22f, 2.8f, 3.7f}, 0x3c4a54, M_METAL, true, .45f, .5f);
      // Clerestory side windows
      if (fine) {
        for (int w = -2; w <= 2; w++)
          block({hx + w * 3.6f, 4.7f, h2z + a * (hd + .04f)}, {1.2f, .55f, .06f}, 0x3a5260, M_PANE, false, .12f);
      }
    }
    // Front header beam sealed flush to wallH + pitched gable roof starting FLUSH at wallH (zero gap!)
    block({hx - side * (hw - .35f), 5.8f, h2z}, {.4f, .30f, hd + .1f}, 0x34424c, M_METAL, true, .48f);
    float ridgeY = wallH + 3.4f, eaveY = wallH - .08f;
    // Roof slopes (both top and underside!)
    slopedQuad({hx - hw - .5f, eaveY, h2z - hd - .45f}, {hx + hw + .5f, eaveY, h2z - hd - .45f},
               {hx + hw + .5f, ridgeY, h2z}, {hx - hw - .5f, ridgeY, h2z}, 0x4b5358, M_METAL, .55f, .4f);
    slopedQuad({hx - hw - .5f, ridgeY - .08f, h2z}, {hx + hw + .5f, ridgeY - .08f, h2z},
               {hx + hw + .5f, eaveY - .08f, h2z - hd - .45f}, {hx - hw - .5f, eaveY - .08f, h2z - hd - .45f}, 0x343a40, M_METAL, .78f, .2f);
    slopedQuad({hx - hw - .5f, ridgeY, h2z}, {hx + hw + .5f, ridgeY, h2z},
               {hx + hw + .5f, eaveY, h2z + hd + .45f}, {hx - hw - .5f, eaveY, h2z + hd + .45f}, 0x424a50, M_METAL, .55f, .4f);
    slopedQuad({hx - hw - .5f, eaveY - .08f, h2z + hd + .45f}, {hx + hw + .5f, eaveY - .08f, h2z + hd + .45f},
               {hx + hw + .5f, ridgeY - .08f, h2z}, {hx - hw - .5f, ridgeY - .08f, h2z}, 0x343a40, M_METAL, .78f, .2f);
    // Exact front & back gable triangles (split into 2 degenerate quads per face, both sides, zero holes!)
    for (float fx : {hx - side * (hw - .38f), hx + side * (hw - .38f)}) {
      slopedQuad({fx, eaveY, h2z - hd}, {fx, eaveY, h2z}, {fx, ridgeY, h2z}, {fx, eaveY, h2z - hd}, 0x3b4852, M_METAL, .56f, .35f);
      slopedQuad({fx, eaveY, h2z - hd}, {fx, ridgeY, h2z}, {fx, eaveY, h2z}, {fx, eaveY, h2z - hd}, 0x323a42, M_METAL, .72f, .25f);
      slopedQuad({fx, eaveY, h2z}, {fx, eaveY, h2z + hd}, {fx, ridgeY, h2z}, {fx, eaveY, h2z}, 0x3b4852, M_METAL, .56f, .35f);
      slopedQuad({fx, eaveY, h2z}, {fx, ridgeY, h2z}, {fx, eaveY, h2z + hd}, {fx, eaveY, h2z}, 0x323a42, M_METAL, .72f, .25f);
    }
    sign(o + vec3{hx - side * (hw + .12f), wallH + .15f, h2z - side * 7.5f}, {0, 0, side * 15.f}, {0, 2.2f, 0}, tAirHangar[1], .26f);
    // Side lean-to workshop annex on the south end
    block({hx + side * 2.f, 1.9f, h2z + hd + 3.f}, {6.f, 1.9f, 3.f}, 0x8a4836, M_BRICK, true, .9f);
    block({hx + side * 2.f, 3.9f, h2z + hd + 3.f}, {6.3f, .16f, 3.2f}, 0x3d3d3a, M_ROOF, true, .95f);
    if (fine) {
      // Stepped colliders for the pitched gable roof
      solidBox(o + vec3{hx - hw - .3f, wallH, h2z - hd}, o + vec3{hx + hw + .3f, wallH + 1.2f, h2z + hd}, SF_METAL);
      solidBox(o + vec3{hx - hw - .3f, wallH + 1.2f, h2z - hd * .68f}, o + vec3{hx + hw + .3f, wallH + 2.3f, h2z + hd * .68f}, SF_METAL);
      solidBox(o + vec3{hx - hw - .3f, wallH + 2.3f, h2z - hd * .34f}, o + vec3{hx + hw + .3f, ridgeY, h2z + hd * .34f}, SF_METAL);
      glowBox({hx, wallH + .5f, h2z - 5.f}, {.4f, .12f, 1.2f}, 0xffe098, .92f);
      glowBox({hx, wallH + .5f, h2z + 5.f}, {.4f, .12f, 1.2f}, 0xffe098, .92f);
      extWarmLight(o + vec3{hx - side * 2.f, wallH, h2z}, 16.f);
      extWarmLight(o + vec3{hx - side * 14.f, 6.2f, h2z}, 18.f);
      // Crates inside Hangar 2 (solid)
      block({hx + side * 8.f, .6f, h2z - 6.f}, {1.2f, .6f, 1.4f}, 0x8c6842, M_WOOD, true, .88f);
      block({hx + side * 8.f, .5f, h2z - 3.5f}, {1.0f, .5f, 1.0f}, 0x7c5a38, M_WOOD, true, .88f);
      // Breakable maintenance props beside Hangar 2 & workshop annex
      prop(PR_DUMPSTER, o + vec3{hx - side * 6.5f, 0, h2z + hd + 3.2f}, side > 0 ? PI / 2 : -PI / 2);
      prop(PR_SAWHORSE, o + vec3{hx - side * (hw + 2.0f), 0, h2z + hd - 1.5f}, .15f);
      prop(PR_CONE, o + vec3{hx - side * (hw + 1.4f), 0, h2z - hd + 1.2f});
    }
  }

  // ---- 4. Staffed FBO / Flight Dispatch Terminal ----
  {
    const float fx = side * (i ? 64.f : 58.f);
    const float fz = i ? -12.f : 36.f;
    // 2-story limestone & brick FBO terminal building
    block({fx, 3.4f, fz}, {8.5f, 3.4f, 10.5f}, i ? 0xc2b8a4 : 0xb8ad98, M_STONE, true, .84f);
    block({fx, 6.95f, fz}, {8.9f, .22f, 10.9f}, 0x42403c, M_ROOF, false, .95f);
    // Upper parapet & rooftop HVAC box
    block({fx, 7.25f, fz}, {8.7f, .2f, 10.7f}, 0xd2cab6, M_STONE, true, .82f);
    if (fine) block({fx + side * 2.5f, 7.8f, fz - 3.f}, {1.8f, .65f, 2.2f}, 0x7c8286, M_METAL, true, .55f);
    // Panoramic apron-side windows
    block({fx - side * 8.54f, 4.7f, fz}, {.08f, 1.15f, 8.6f}, 0x3b5868, M_PANE, false, .12f);
    block({fx - side * 8.54f, 1.8f, fz}, {.08f, 1.1f, 7.8f}, 0x4c6878, M_PANE, false, .12f);
    // Airfield title sign & Flight Dispatch awning canopy
    sign(o + vec3{fx - side * 8.65f, 5.75f, fz - side * 6.5f}, {0, 0, side * 13.f}, {0, 1.95f, 0}, tAirfield[i], .34f);
    // Awning over the outdoor staffed dispatch counter (solid)
    block({fx - side * 10.8f, 3.05f, fz}, {2.4f, .16f, 5.2f}, i ? 0x1a385c : 0x7e2226, M_CLOTH, true, .82f);
    sign(o + vec3{fx - side * 13.25f, 2.85f, fz - side * 3.8f}, {0, 0, side * 7.6f}, {0, 1.2f, 0}, tAirDispatch, .38f);
    // Canopy support posts & outdoor dispatch counter desk
    if (fine) {
      for (float dz : {-4.6f, 4.6f}) {
        vec3 pp = o + vec3{fx - side * 12.8f, 0, fz + dz};
        m.st = S(0x282c30, M_METAL, .45f);
        m.cyl(pp, pp + vec3{0, 3.0f, 0}, .08f, .08f, 6);
        solidBox(pp + vec3{-.12f, 0, -.12f}, pp + vec3{.12f, 3.0f, .12f}, SF_METAL);
      }
      // Staffed dispatch podium & flight schedule board right at airfieldDispatch(i)
      vec3 dp = airfieldDispatch(i) - o;
      block({dp.x + side * 2.2f, .55f, dp.z}, {.55f, .55f, 1.8f}, 0x5c3e26, M_WOOD, true, .84f);
      block({dp.x + side * 2.2f, 1.12f, dp.z}, {.65f, .06f, 1.9f}, 0xd4ccb8, M_STONE, false, .78f);
      // Breakable waiting bench & trash can outside FBO terminal
      prop(PR_BENCH, o + vec3{fx - side * 10.2f, 0, fz - 7.8f}, side > 0 ? PI : 0);
      prop(PR_TRASH, o + vec3{fx - side * 10.2f, 0, fz + 7.6f});
      // Warm glow under dispatch canopy + interior lobby light
      glowBox({fx - side * 10.6f, 2.92f, fz}, {.25f, .08f, 3.2f}, 0xffe29a, .9f);
      extWarmLight(o + vec3{fx - side * 11.2f, 2.7f, fz}, 14.f);
      extWarmLight(o + vec3{fx - side * 9.5f, 5.2f, fz}, 13.f);
    }
  }

  // ---- 5. Upgraded Air Traffic Control Tower ----
  {
    const float tx = side * (i ? 56.f : 54.f);
    const float tz = i ? 16.f : 16.f;
    // Limestone plinth & tapered shaft
    block({tx, 1.4f, tz}, {3.8f, 1.4f, 3.8f}, 0xc8bfa8, M_STONE, true, .84f);
    block({tx, 8.6f, tz}, {3.1f, 5.8f, 3.1f}, i ? 0xa8a496 : 0x9c543e, i ? M_STONE : M_BRICK, true, .88f);
    // Vertical recessed stairwell window strip
    if (fine) block({tx - side * 3.15f, 8.2f, tz}, {.08f, 4.6f, .75f}, 0x3b5868, M_PANE, false, .12f);
    // Cantilevered observation deck & catwalk railing
    block({tx, 14.7f, tz}, {5.6f, .38f, 5.6f}, 0xc8bfa8, M_STONE, true, .82f);
    // Panoramic ATC cab (dark steel mullions + reflective green-tinted glass)
    block({tx, 16.6f, tz}, {4.5f, 1.65f, 4.5f}, 0x365664, M_PANE, true, .10f);
    block({tx, 18.45f, tz}, {5.3f, .32f, 5.3f}, 0x3b3d3e, M_ROOF, true, .92f);
    block({tx, 18.72f, tz}, {5.4f, .12f, 5.4f}, 0xc8bfa8, M_STONE, false, .82f);
    if (fine) {
      // Corner mullions & catwalk safety rails
      for (float a : {-1.f, 1.f}) {
        for (int j = -2; j <= 2; j++) {
          block({tx + a * 4.55f, 16.6f, tz + j * 2.2f}, {.10f, 1.65f, .10f}, 0x22272b, M_METAL, false, .45f);
          block({tx + j * 2.2f, 16.6f, tz + a * 4.55f}, {.10f, 1.65f, .10f}, 0x22272b, M_METAL, false, .45f);
        }
        // Catwalk guard rails around y = 15.85
        block({tx + a * 5.45f, 15.85f, tz}, {.06f, .06f, 5.45f}, 0x2c3236, M_METAL, false, .45f);
        block({tx, 15.85f, tz + a * 5.45f}, {5.45f, .06f, .06f}, 0x2c3236, M_METAL, false, .45f);
        for (int j = -2; j <= 2; j++) {
          block({tx + a * 5.45f, 15.4f, tz + j * 2.6f}, {.05f, .52f, .05f}, 0x2c3236, M_METAL, false, .45f);
          block({tx + j * 2.6f, 15.4f, tz + a * 5.45f}, {.05f, .52f, .05f}, 0x2c3236, M_METAL, false, .45f);
        }
      }
      // Interior ATC console glow & light
      glowBox({tx, 16.0f, tz}, {2.2f, .45f, 2.2f}, 0xffe29a, .55f);
      extWarmLight(o + vec3{tx, 16.8f, tz}, 12.f);
      // Rooftop radar dish mast + fiberglass weather radome + green/white airport beacon + VHF antennas
      vec3 rBase = o + vec3{tx, 18.8f, tz};
      m.st = S(0x3a4044, M_METAL, .45f);
      m.cyl(rBase, rBase + vec3{0, 2.2f, 0}, .16f, .12f, 6);
      block({tx, 21.1f, tz}, {.22f, .65f, 1.85f}, 0xd6d8dc, M_METAL, false, .32f, .6f);
      // Fiberglass radar dome + green/white rotating beacon head
      m.st = S(0xeceae2, M_PLAIN, .45f);
      m.ball(o + vec3{tx - side * 2.1f, 19.75f, tz - 1.8f}, {1.05f, .95f, 1.05f}, 10, 6);
      m.st = S(0x383c40, M_METAL, .48f);
      m.cyl(o + vec3{tx - side * 2.1f, 18.8f, tz + 2.0f}, o + vec3{tx - side * 2.1f, 21.4f, tz + 2.0f}, .12f, .09f, 6);
      glowBox({tx - side * 2.1f, 21.6f, tz + 1.82f}, {.24f, .24f, .16f}, 0x4ef07a, .98f);
      glowBox({tx - side * 2.1f, 21.6f, tz + 2.18f}, {.24f, .24f, .16f}, 0xffffff, .98f);
      for (float dz : {-2.8f, 2.8f}) {
        vec3 aBase = o + vec3{tx + side * 2.2f, 18.8f, tz + dz};
        m.st = S(0x383c40, M_METAL, .45f);
        m.cyl(aBase, aBase + vec3{0, 3.1f, 0}, .06f, .04f, 5);
        glowBox({tx + side * 2.2f, 22.0f, tz + dz}, {.20f, .20f, .20f}, 0xff2814, .98f);
      }
    } else {
      glowBox({tx, 21.5f, tz}, {.24f, .24f, .24f}, 0xff2814, .95f);
    }
  }

  // ---- 6. Aviation Fuel Farm (AvGas 100LL & Jet-A Tanks + Dispenser) ----
  {
    const float ux = side * (i ? 66.f : 60.f);
    const float uz = i ? 120.f : 124.f;
    // Concrete containment pad & low safety berm
    block({ux, .22f, uz}, {8.5f, .22f, 11.5f}, 0x908e88, M_STONE, true, .9f);
    // Twin horizontal cylindrical aviation fuel tanks
    for (int t = 0; t < 2; t++) {
      float tz = uz + (t ? 3.8f : -3.8f);
      vec3 ta = o + vec3{ux - 5.2f, 2.15f, tz}, tb = o + vec3{ux + 5.2f, 2.15f, tz};
      m.st = S(0xe8e6de, M_METAL, .36f, 0.f, .45f);
      m.cyl(ta, tb, 1.55f, 1.55f, 12);
      // Red/gold aviation fuel identification stripe band around tank middle
      m.st = S(t ? 0xd4961a : 0xb41e20, M_METAL, .40f);
      m.cyl(o + vec3{ux - 1.1f, 2.15f, tz}, o + vec3{ux + 1.1f, 2.15f, tz}, 1.58f, 1.58f, 12);
      if (fine) {
        solidBox(o + vec3{ux - 5.4f, 0, tz - 1.6f}, o + vec3{ux + 5.4f, 3.7f, tz + 1.6f}, SF_METAL);
        // Concrete support saddles
        for (float sx : {-3.4f, 3.4f}) block({ux + sx, .75f, tz}, {.45f, .75f, 1.45f}, 0x7c7a74, M_STONE, false, .9f);
      }
    }
    // Pump dispenser cabinet & hazard sign facing the apron
    block({ux - side * 9.8f, .95f, uz}, {.75f, .95f, 1.8f}, 0xb42420, M_METAL, true, .42f);
    sign(o + vec3{ux - side * 10.65f, 1.45f, uz - side * 2.4f}, {0, 0, side * 4.8f}, {0, 1.0f, 0}, tAirFuel, .22f);
    if (fine) {
      // Yellow steel safety bollards around the fuel island (solid) + breakable fire hydrant & cones
      for (float dz : {-10.5f, -5.f, 0.f, 5.f, 10.5f}) {
        vec3 bp = o + vec3{ux - side * 11.4f, 0, uz + dz};
        m.st = S(0xf0b81c, M_METAL, .42f);
        m.cyl(bp, bp + vec3{0, 1.05f, 0}, .11f, .11f, 6);
        solidBox(bp + vec3{-.14f, 0, -.14f}, bp + vec3{.14f, 1.05f, .14f}, SF_METAL);
      }
      prop(PR_HYDRANT, o + vec3{ux - side * 11.4f, 0, uz - 12.6f});
      prop(PR_CONE, o + vec3{ux - side * 12.8f, 0, uz - 8.f});
      prop(PR_CONE, o + vec3{ux - side * 12.8f, 0, uz + 8.f});
      // Floodlight pole for the fuel farm (solid)
      vec3 fp = o + vec3{ux - side * 10.5f, 0, uz + 10.5f};
      m.st = S(0x3a3e42, M_METAL, .48f);
      m.cyl(fp, fp + vec3{0, 8.2f, 0}, .12f, .08f, 6);
      solidBox(fp + vec3{-.15f, 0, -.15f}, fp + vec3{.15f, 8.2f, .15f}, SF_METAL);
      glowBox({ux - side * 10.5f, 8.2f, uz + 10.5f}, {.45f, .16f, .45f}, 0xffe096, .92f);
      extWarmLight(o + vec3{ux - side * 10.5f, 7.8f, uz + 10.5f}, 16.f);
    }
  }

  // ---- 7. Ground Support Equipment (Air Stairs, GPU Cart, Cargo Pallets, Windsock) ----
  if (fine) {
    // Mobile Passenger Air Stairs parked near FBO (walkable stepped colliders!)
    const float sx = side * (i ? 47.5f : 46.5f);
    const float sz = i ? 4.f : 52.f;
    block({sx, .38f, sz}, {1.15f, .24f, 2.3f}, 0xe6ae1e, M_METAL, true, .45f);
    for (int st = 0; st < 7; st++) {
      block({sx, .62f + st * .38f, sz - 1.5f + st * .48f}, {.82f, .08f, .24f}, 0x5c6268, M_METAL, true, .55f);
    }
    block({sx, 3.25f, sz + 1.9f}, {.92f, .08f, .75f}, 0x5c6268, M_METAL, true, .55f);
    for (float dx : {-.86f, .86f}) {
      m.st = S(0xf0b81c, M_METAL, .42f);
      m.cyl(o + vec3{sx + dx, 1.2f, sz - 1.6f}, o + vec3{sx + dx, 4.1f, sz + 2.2f}, .045f, .045f, 5);
    }
    prop(PR_CONE, o + vec3{sx - side * 1.6f, 0, sz - 2.4f});
    prop(PR_CONE, o + vec3{sx - side * 1.6f, 0, sz + 2.6f});
    // Yellow Ground Power Unit (GPU) generator cart near Hangar 1
    const float gx = side * (i ? 47.f : 46.f), gz = h1z + 19.5f;
    block({gx, .68f, gz}, {.72f, .52f, 1.15f}, 0xf0b41c, M_METAL, true, .42f);
    block({gx, .22f, gz}, {.78f, .08f, 1.25f}, 0x26282c, M_METAL, false, .55f);
    prop(PR_CONE, o + vec3{gx - side * 1.3f, 0, gz});
    // Air-cargo roller staging deck, aluminum ULD containers & crates by dispatch apron (solid)
    const float cx = side * (i ? 51.f : 48.f), cz = i ? -28.f : 22.f;
    block({cx, .35f, cz}, {1.8f, .35f, 3.4f}, 0x586068, M_METAL, true, .55f);
    block({cx, .95f, cz - 1.6f}, {1.05f, .65f, 1.05f}, 0xc8ced2, M_METAL, true, .32f, .65f);
    block({cx, .95f, cz + 1.2f}, {1.05f, .65f, 1.05f}, 0xb8c0c4, M_METAL, true, .34f, .60f);
    // Open steel GA aircraft tie-down shade carport on the north apron
    const float shX = side * (i ? 72.f : 62.f), shZ = i ? -136.f : -134.f;
    block({shX, 4.4f, shZ}, {8.5f, .18f, 14.f}, 0x48545c, M_METAL, true, .52f, .35f);
    for (float sz : {-12.5f, 0.f, 12.5f}) {
      block({shX + side * 7.6f, 2.2f, shZ + sz}, {.22f, 2.2f, .22f}, 0x343a40, M_METAL, true, .5f);
    }
    // Painted service bays for airport ground vehicles
    for (int slot = 0; slot < 2; slot++) {
      vec3 sp = airfieldServiceStand(i, slot) - o;
      for (float a : {-1.f, 1.f}) block(sp + vec3{a * 2.1f, .016f, 0}, {.08f, .01f, 4.2f}, 0xeceae2, M_PLAIN, false);
    }
  }

  // Windsock & Segmented Circle on the runway shoulder (clear of -21..21 runway box & freeing north apron for GA carport)
  vec3 pole = o + vec3{-side * 33.f, 0, -124.f};
  if (fine) {
    solidBox(pole + vec3{-.14f, 0, -.14f}, pole + vec3{.14f, 7.5f, .14f}, SF_METAL);
    for (int s = 0; s < 8; s++) {
      float ang = TAU * s / 8.f;
      block({pole.x - o.x + cosf(ang) * 4.5f, .015f, pole.z - o.z + sinf(ang) * 4.5f}, {.55f, .01f, .55f}, 0xf0eee8, M_PLAIN, false);
    }
  }
  m.st = S(0xd8dad8, M_METAL, .48f);
  m.cyl(pole, pole + vec3{0, 7.5f, 0}, .11f, .07f, 8);
  for (int j = 0; j < 6; j++) {
    m.st = S(j % 2 ? 0xffffff : 0xe05020, M_CLOTH, .84f);
    vec3 p = pole + vec3{0, 7.5f - j * .14f, j * .55f};
    m.cyl(p, p + vec3{0, -.14f, .55f}, .46f - j * .05f, .41f - j * .05f, 10);
  }

  // ---- 8. Causeway Curb, Promenade Rails & Skate Plaza (Preserved & Polished) ----
  if (!i) {
    for (float cs : {-1.f, 1.f}) {
      block({(shore + 42) / 2, .32f, cs * 5.8f}, {(fabsf(shore) - 42) / 2, .32f, .2f}, 0x9b9791, M_STONE, true);
      if (fine) pipeRail(o + vec3{43.f, 1.02f, cs * 5.8f}, o + vec3{shore - 12.f, 1.02f, cs * 5.8f}, .045f, S(0x3a464e, M_METAL, .45f), "Causeway Rail", 4.f);
    }
    block({(shore + 42) / 2, .014f, 4.9f}, {(fabsf(shore) - 42) / 2, .01f, .1f}, 0xf4cf73, M_PLAIN, false);
  }
  vec3 c = AIR_PARK[i], pad = c - o;
  float width = i ? 10 : 23, depth = i ? 30 : 18;
  block(pad + vec3{0, -6, 0}, {width, 6, depth}, i ? 0xaaa79c : 0xb7af9f, M_SIDEWALK, true);
  auto edge = [&](float x0, float z0, float x1, float z1, float h, const char *name) {
    extGrindLedge(c + vec3{x0, 0, z0}, c + vec3{x1, h, z1}, i ? 0x864939 : 0x797675, 0xb8b8b2, name, fine);
  };
  if (i) {
    edge(-8, -14, -6.5f, 4, .44f, "Bergenline Bench");
    edge(5, 1, 7, 17, .58f, "Hangar Ledge");
    if (fine) {
      for (float a : {-1.f, 1.f})
        quarter(c.x, c.z + a * 26, a * PI / 2, 1.65f, 8, a > 0 ? 2.8f : 2.1f, 1.5f, "Palisade Halfpipe", c.y);
      kicker(c.x - 3, c.z + 5, PI / 2, 1.8f, 2, .95f, c.y);
      kicker(c.x - 3, c.z + 12, -PI / 2, 1.8f, 2, .95f, c.y);
      pipeRail(c + vec3{2, .48f, -16}, c + vec3{2, .48f, -2}, .045f, S(0xd39422, M_METAL, .4f), "Taxiway Rail", 3, true);
    }
  } else {
    edge(-14, 5, -4, 6.6f, .52f, "Pier Bench");
    edge(5, 5, 14, 6.6f, .38f, "Pier Bench");
    edge(-5, -11, 5, -9, .65f, "Riverfront Ledge");
    if (fine) {
      for (float a : {-1.f, 1.f}) {
        quarter(c.x + a * 19, c.z - 1, a > 0 ? 0 : PI, 1.45f, 11, 2, 1.25f, "Hudson Quarter", c.y);
        kicker(c.x + a * 2, c.z - 2, a > 0 ? PI : 0, 2, 3, 1.1f, c.y);
      }
      pipeRail(c + vec3{-8, .47f, 2.1f}, c + vec3{8, .47f, 2.1f}, .044f, S(0x22456a, M_METAL, .4f), "Hudson Flat Bar", 3, true);
      pipeRail(c + vec3{-22, 1, -17.6f}, c + vec3{22, 1, -17.6f}, .055f, S(0x33404a, M_METAL), "Pier Edge", 3, true);
    }
  }
  for (float a : {-1.f, 1.f}) {
    vec3 lamp = c + vec3{a * (width - 1), 0, -depth + 1};
    m.st = S(0x353934, M_METAL);
    m.cyl(lamp, lamp + vec3{0, 6, 0}, .11f, .07f, 8);
    m.st = S(0xffdb94, M_GLOW, .5f, .85f);
    m.box(lamp + vec3{0, 6, 0}, {.4f, .12f, .4f});
    if (fine) extWarmLight(lamp + vec3{0, 5.7f, 0}, 15);
  }
}
}  // namespace gridlock_kit_impl

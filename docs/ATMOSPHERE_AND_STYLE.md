# GRIDLOCK '02 — Fall 2002 NYC Art & Atmosphere Bible

Use this guide whenever creating landmarks, vehicles, shops, or street vignettes. The goal is that every new addition feels indistinguishable from the original game's handcrafted **October 2002 Midtown Manhattan & Palisade Heights, NJ** world.

---

## 1. The Setting & Era Rules (October 2002)

### DO (Authentic Fall 2002 NYC)
- **Architecture**: Pre-war red/ochre brick tenements, carved Indiana limestone cornices, brownstone stoops, 1920s–1930s Art Deco setbacks (Empire State, Chrysler, Rockefeller), 1950s–1970s International Style curtain-wall slabs (Lever House, Seagram), wooden rooftop water towers, fire escapes, iron bollards, granite pocket plazas.
- **Street Tech & Culture**: Payphones, yellow coin newsboxes, VHS/DVD rental stores, CD & vinyl shops, pagers & calling cards, 1-hour film photo labs, street steam stacks, hot dog & pretzel carts, hand-painted deli awnings, green subway entrances.
- **Vehicles**: Boxy 1980s–2002 sedans, Crown-Vic-style cabs & cop cars, step-vans, box delivery trucks with graffiti tags, Type-III ambulances, classic fire pumpers, 90s SUVs, wood-panel station wagons, muscle cars, scooters, BMX bikes.
- **Lighting & Mood**: Crisp golden-amber autumn sunlight, fallen/amber-gold tree canopies (`0xb7a52a`, `0xd99a1e`, `0xc8761c`), warm sodium-vapor streetlamps at dusk (`{1.f, 0.80f, 0.52f}`), cozy illuminated shop interiors, subtle rain puddles.

### DO NOT (Atmosphere Breakers)
- **No Cyberpunk / Sci-Fi**: No magenta/cyan LED light strips running up skyscrapers, no holographic signs, no futuristic concept cars.
- **No Post-2005 Architecture or Tech**: No ultra-thin Billionaires' Row glass pencil supertalls, no giant modern curved LED facades outside Times Square, no smartphones/QR codes/rideshare decals/electric scooters.
- **No Untextured Plastic Cubes**: Never build a skyscraper out of `M_PLAIN` flat colors! Always use `M_FACADE`, `M_CURTAIN`, `M_BRICK`, or `M_STONE` with stone plinths, cornices, and rooftop details.
- **No Oversaturated Candy Colors**: Keep masonry, concrete, and civilian cars muted and slightly weathered. Reserve bright colors for awnings, shop signs, emergency stripes, cabs (`0xf2b21a`), and subtle neon window signs.
- **No Real Trademarked Logos**: Follow the game's playful fictionalization style (*Zip Cola*, *Buzzline Wireless*, *Meridian Center*, *Crown Tower*, *Metro EMS*, *No Questions Auto Paint*, *Sal's Surplus*).

---

## 2. Approved Color Swatches (Copy-Paste Hex)

### Masonry & Architecture
| Material | Hex Codes | Notes |
| --- | --- | --- |
| **NYC Red / Terracotta Brick** | `0x8e3a2c`, `0x884638`, `0x945a44`, `0x7a3428` | Firehouses, tenements, pre-war lofts |
| **Warm Ochre / Tan Brick** | `0xb89668`, `0xa8825a`, `0x9c7858` | Pre-war apartments, midtown hotels |
| **Indiana Limestone / Trim** | `0xc9bfa8`, `0xd8d0be`, `0xb8ae9c` | Cornices, bases, arches, Art Deco slabs |
| **Weathered Granite / Pavers** | `0xa89f92`, `0x9c958a`, `0x7c7872` | Plazas, steps, skateable ledges |
| **Mid-Century Curtain Glass** | `0x5a8286`, `0x6a9a94`, `0x4a6878` | Use with `M_CURTAIN`, `rough = 0.16f` |
| **Cast Iron / Dark Metal** | `0x24282a`, `0x2b2d31`, `0x3c4a4a` | Bollards, railings, mullions, fire escapes |
| **Roof Tar & Gravel** | `0x5a554e`, `0x464440`, `0x5e5850` | Always use `M_ROOF`, `rough = 0.95f` |
| **Awnings & Canopies** | `0x1e5a3a` (forest green), `0x8a2424` (burgundy), `0x1a345c` (navy), `0xb87a24` (ochre) | Use with `M_CLOTH`, `rough = 0.82f` |

### Vehicles & Municipal Fleets
| Fleet / Role | Hex Codes | Notes |
| --- | --- | --- |
| **NYC Taxi Yellow** | `0xf2b21a` | Classic medallion cab amber |
| **Police / EMS / Transit White** | `0xeef0f2`, `0xf2f2ee` | Pair with `0x173a8a` (NYPD blue) or `0xb3141b` / `0xd94814` (EMS/FDNY crimson & orange) |
| **Civilian Muted Cars** | `0x23402f`, `0xa9aeb2`, `0x1b2436`, `0xd8d6cc`, `0x15161a`, `0x7a1f24`, `0x3c5a7a`, `0x8a7a5a` | Realistic late-90s NYC traffic |
| **Rubber / Tires / Bumpers** | `0x18181a`, `0x2a2c2f` | Use `M_RUBBER` (`0.88f`) or `M_PLAIN` (`0.65f`) |
| **Chrome / Brushed Steel** | `0xd4d8dc`, `0xb6bbc0` | `M_METAL`, `rough = 0.14–0.28f`, `param = 0.9f` |

---

## 3. Shader Material Cheat Sheet (`enum Mat`)

| `Mat` | Roughness | `param` | Best Used For |
| --- | --- | --- | --- |
| `M_FACADE` | `0.88–0.92` | `0.0..0.875` (`style/8.f`) | Whole walls of lit/unlit NYC windows on a single quad! |
| `M_CURTAIN` | `0.15–0.22` | `0.0` | Reflective glass-and-mullion office towers |
| `M_BRICK` | `0.88–0.92` | `0.0` | Procedural running-bond brick walls |
| `M_STONE` | `0.78–0.88` | `0.6–1.0` | Carved limestone, cornices, granite ledges |
| `M_PAVER` | `0.85–0.90` | `0.5` | Plaza flagstones, courtyard paving |
| `M_ROOF` | `0.95` | `0.0` | Flat rooftop gravel/tar |
| `M_METAL` | `0.14–0.55` | `0.3–1.0` | Chrome (`0.14, 0.95`), painted steel (`0.45, 0.5`), iron |
| `M_WOOD` | `0.88–0.92` | `0.5–1.0` | Water towers, benches, piers, doors |
| `M_CLOTH` | `0.80–0.90` | `0.0` | Awnings, umbrellas, flags |
| `M_SIGN` | `0.30–0.45` | `0.0` | `gAtlas` painted decals & signs (`col = 0xffffff`, optional `emis = 0.05–0.30`) |
| `M_GLOW` | `0.35–0.50` | `0.0` | Lamps, siren lenses, subtle neon (`emis = 0.45–0.75`) |
| `M_CARPAINT` | `0.24–0.32` | `0.0` | Glossy vehicle body panels |
| `M_RUBBER` | `0.85–0.90` | `0.0` | Tires, bumper rub strips |
| `M_PANE` | `0.08` | `0.0` | Dark reflective vehicle/door windows |
| `M_WATER` | `0.06–0.10` | `0.0` | Fountain basins & reflecting pools |
| `M_SCREEN` | `0.30–0.50` | `0.0–0.9375` (channel/16) | Animated TV billboards/screens (`emis ≈ 0.25–0.30`, `param` selects the broadcast channel) |

---

## 4. Real-World Metric Scale & Mobile GPU Budgets

### Proportions
- **Curb height**: `CURB = 0.14m`
- **Sidewalk width**: `5.0m` (avenues), `5.5m` (streets)
- **Standard Manhattan block**: ~`160m` (E–W) × ~`64m` (N–S); safe `ExtPad` ≈ `149m × 53m`
- **Ground-floor retail / lobby height**: `4.0–5.5m`
- **Typical upper floor height**: `3.3–3.8m` (tenement: 4–6 floors = `15–23m`; mid-rise: `30–55m`; Midtown tower: `75–160m`)
- **Doorway**: `1.1m × 2.3m` (person), `3.0–3.5m × 3.8m` (firehouse/garage bay)
- **Skateable ledge height**: `0.45–0.65m`
- **Cars**: length `3.9–5.5m` (`half.x = 1.95–2.75m`), width `1.7–2.1m` (`half.z = 0.84–1.05m`)
- **Box trucks / ambulances**: length `5.9–7.5m` (`half.x = 2.95–3.75m`), height `2.5–3.2m`

### Mobile Android GLES 3.2 Budgets (Enforced by `--verify-all-ext`)
- **Landmark near mesh**: `≤ 45,000` triangles
- **Landmark far mesh**: `≤ 6,000` triangles
- **Landmark solids**: `≤ 250` per block
- **Landmark point lights**: `≤ 24` per block (radius `≤ 24m`)
- **Vehicle LOD0**: `≤ 40,000` triangles
- **Atlas textures**: Keep each `gAtlas.add(w, h, ...)` compact (`≤ 640×256` for banners/liveries, `≤ 512×256` for signs) so VRAM stays lean on Android phones (each atlas page is `2048×2048`, allocated in whole pages).

---

## 5. Signage & Naming Tone
Use grounded, slightly wry New York names and short punchy copy:
- **Fonts**: `F_COND` (condensed sans), `F_IMPACT` (bold signage), `F_FUTURA` (modern/mid-century), `F_COPPER` (classic limestone/institutional), `F_ROCK` (slab serif deli/hardware), `F_BRUSH` (bakery/Italian), `F_MARK` (hand-lettered/graffiti), `F_HELV` (clean subtitles), `F_CHALK` (sidewalk chalk/park posters), `F_VCR` (LED/digital).
- **Examples**: `"ENGINE 48 * LADDER 14"`, `"CLINTON BAGELS — FRESH BAKED * LOX * COFFEE"`, `"CHANNEL 9 EYEWITNESS NEWS"`, `"CHILLER'S SOFT SERVE"`, `"THE KINGSWELL GRAND — EST. 1929"`.

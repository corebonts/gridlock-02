# GRIDLOCK '02 — Curated City Expansion Backlog

A pre-vetted catalog of **Fall 2002 NYC** landmarks, vehicles, street vignettes, and storefront shops ready to hand directly to **GLM**, **Helium**, or any coding agent.

Each proposed landmark block in section 1 has been verified **conflict-free** via `python3 tools/gridlock_kit.py check-block <AV> <ST>` (no overlap with built-in `BK_*` landmarks, Broadway cuts, the 57th St bridge viaduct, missions, refuges, pickups, or tapes).

---

See the [world improvement plan](#5-world-improvement-plan) for priorities, neighborhood ideas, side missions and infrastructure proposals.

## How to Use This Backlog with GLM / Helium

Copy the **Prompt** from any item below and paste it to your AI model. Because `AGENTS.md`, `.agents/skills/`, and `tools/gridlock_kit.py` are in the repo, the model will automatically scaffold, build, audit, and render a PNG contact sheet.

---

## 1. Midtown & Hell's Kitchen Landmarks

| # | Idea | Verified Block | District | Difficulty | Key Visual & Gameplay Hooks |
| --- | --- | --- | --- | --- | --- |
| L2 | **The Literary Hotel (Algonquin-style)** | `A6, 44` (6th–5th, 44th–45th) | Midtown | **Easy** | 12-story Beaux-Arts red brick & cream terracotta boutique hotel with burgundy entrance canopy, brass blade sign, flanked by Theater/Midtown clubhouses. |
| L3 | **57th St Art & Music Gallery Row** | `A6, 57` (6th–5th, 57th–58th) | Midtown | **Easy** | Elegant pre-war limestone art galleries & piano showrooms across from Carnegie Hall, with arched windows, black canopies, and granite display steps. |
| L6 | **11th Ave Auto Row & Vintage Showroom** | `A11, 48` (11th–10th, 48th–49th) | Hell's Kitchen | **Easy** | Art Deco white terracotta dealership facade with large glass showroom bays, rooftop neon dealer sign, and open service courtyard. |

### Completed landmarks

| ID | Landmark | Block |
| --- | --- | --- |
| L1 | Waterfall Court | `A5, 52` |
| L4 | Ninth Avenue Market & Moonlight Diner | `A9, 48` |
| L5 | West Side Bus Depot & Rooftop Court | `A11, 41` |
| L7 | The Kingswell Grand | `APARK, 49` |
| L8 | Daily Globe | `A3, 42` |
| L9 | Tudor Overlook | `A2, 42` |
| L10 | Diamond Arcade | `A6, 47` |
| L11 | East Side Clocktower & Bank Hall | `A3, 48` |
| L12 | Engine 48 Firehouse & Clinton Pocket Plaza | `A10, 48` |
| L13 | Atlantic Crown | `A6, 51` |
| L14 | Manhattan Broadcast Tower | `A11, 46` |
| L15 | Metropolitan General Hospital | `A3, 37` |
| L16 | East Side Steam | `A2, 37` |
| L17 | Piece Goods Row | `A9, 37` |
| L18 | Lincoln Arts Plaza | `A10, 62` |
| L19 | North Gallery | `A5, 62` |
| — | Hamilton Hall (`hamilton_hall`) | `A6, 69` |
| — | Lantern Market (`lantern_market`) | `A5, 33` (3×1) |
| — | Hudson Freight (`hudson_freight`) | `A11, 33` (2×1) |
| — | Palisade Tunnel (`jersey_tunnel`) | `A12, 33` |
| — | Jade Court (`jade_court`) | `AMAD, 30` |
| — | Pacific Imports (`pacific_imports`) | `A11, 31` |
| — | South Banks Plaza (`south_banks`) | `APARK, 26` |

---

## 2. Fall 2002 NYC Vehicles

| # | Vehicle | Base Chassis | Difficulty | Visual & Gameplay Flavor |
| --- | --- | --- | --- | --- |
| V1 | `[DONE]` **Metro Post Mail Van** (`mailvan`, `VK_MAILVAN`) | `van` | **Easy** | Crisp white boxy postal step-van with navy & crimson horizontal stripes, `"METRO POST * US MAIL"` decals, right-side sliding door look, work-hours boost. |
| V2 | **Channel 9 Live News Van** (`newsvan`) | `van` | **Easy** | White/navy/gold `"CITY NEWS 9 * LIVE TRUCK"` van with roof-mounted parabolic satellite dish, telescoping mast, and rooftop amber beacon. |
| V3 | **Chiller's Ice Cream Truck** (`icecream`) | `van` | **Easy** | Cream & sky-blue striped vending truck with side serving window awning, giant rooftop soft-serve cone sculpture, `"CHILLER'S SOFT SERVE"` sign. |
| V4 | `[DONE]` **Checker Classic Cab** (`oldcab`, `VK_OLDCAB`) | `sedan` | **Easy** | Retro 1980s yellow cab with classic black-and-white checkered waist band, chrome bumpers, vintage roof medallion, rare nostalgic Midtown spawn. |
| V5 | `[DONE]` **Suburban Woodie Wagon** (`wagon`, `VK_WAGON`) | `suv` | **Easy** | Long-roof 1990s family station wagon with warm woodgrain side panels (`M_WOOD`), roof luggage rack, boosted spawn in Palisade Heights NJ & bridge. |
| V6 | `[DONE]` **Metro Fire Engine (Engine 48 Pumper)** (`firetruck`, `VK_FIRETRUCK`) | `truck` | **Medium** | Glossy FDNY-style red pumper truck (`0xb3141b`) with white cab roof, chrome bumper, side hose reels, rooftop aluminum ladder, red/white lightbar, `hasSiren = true`. |
| V7 | **Armored Bullion Truck** (`armored`) | `truck` | **Medium** | Heavy dark-navy & steel riveted cash-transit truck (`"ATLAS ARMORED"`), barred slit windows, rear step, high mass (`6800 kg`), Midtown/Bank District boost. |
| V8 | **Midtown Tow Truck** (`towtruck`) | `truck` | **Medium** | Yellow/black `"BOROUGH TOWING 24HR"` flatbed/boom wrecker with amber roof lightbar, rear A-frame boom, and twin work floodlamps. |
| V9 | `[DONE]` **Con-Power Utility Bucket Truck** (`bucket_truck`, `VK_BUCKET_TRUCK`) | `truck` | **Medium** | Bright safety-orange & blue NYC utility truck with folded fiberglass cherry-picker boom on roof, side tool lockers, and amber beacon. |
| V10 | `[DONE]` **90s Hell's Kitchen Street Coupe** (`coupe`, `VK_COUPE`) | `compact` | **Medium** | Low-slung tuned 90s hatchback/coupe with rear wing, twin exhausts, dark alloy wheels (`WPR_EXOTIC`), brisk handling, Hell's Kitchen & NJ night boost. |
| V11 | `[DONE]` **Worksite Pickup Truck** (`pickup`, `VK_PICKUP`) | `suv` | **Medium** | Classic boxy 90s pickup with open rear cargo bed, wooden bed crates & toolbox, rugged bumper, boosted in NJ, Piers, and Garment District. |
| V12 | **City Sanitation Compactor** (`garbagetruck`) | `truck` | **Hard** | White & forest-green `"DEPT. OF SANITATION"` heavy rear-loader compactor truck with angled hopper tail, boosted at night & early morning (`nightMult = 2.5f`). |

*Other completed extension vehicles in `src/entities/ext/vehicles_registry.inc`: `ambulance` (`VK_AMBULANCE`), `hudson` (`VK_HUDSON`), `falcon` (`VK_FALCON`), `viper` (`VK_VIPER`), `jetski` (`VK_JETSKI`), `runabout` (`VK_RUNABOUT`), `skiff` (`VK_SKIFF`), `sailboat` (`VK_SAILBOAT`), `rowboat` (`VK_ROWBOAT`), `fueltruck` (`VK_FUELTRUCK`), `airtug` (`VK_AIRTUG`), `parks` (`VK_PARKS`), `meter` (`VK_METER`), `inspector` (`VK_INSPECTOR`), `trike` (`VK_TRIKE`), `boxsedan` (`VK_BOXSEDAN`), `hothatch` (`VK_HOTHATCH`), `roadster` (`VK_ROADSTER`), `roadster_ht` (`VK_ROADSTER_HT`), `heli` (`VK_HELI`), and `golfcart` (`VK_GOLFCART`).*

### Ready-to-Paste Prompts (Vehicles)
- **Easy (`V2`)**: *"Follow `.agents/skills/gridlock-add-vehicle/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to add **Channel 9 Live News Van** (`newsvan`, base `van`): white body with navy/yellow `"CITY NEWS 9 — EYEWITNESS LIVE"` decals, a roof-mounted white satellite dish + folded mast, and balanced Midtown/Theater traffic weights. Run `python3 tools/gridlock_kit.py verify --vehicle newsvan --asan`."*
- **Medium (`V7`)**: *"Follow `.agents/skills/gridlock-add-vehicle/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to add **Armored Bullion Truck** (`armored`, base `truck`): heavy dark-navy & steel riveted cash-transit truck (`"ATLAS ARMORED"`), barred slit windows, rear step, high mass (`6800 kg`), and Midtown/Bank District traffic weights. Run `python3 tools/gridlock_kit.py verify --vehicle armored --asan`."*

---

## 3. Street Vignettes (Central Park, Piers, East River & New Jersey)

| # | Vignette | Zone & Suggested Anchor `(x, z)` | Difficulty | What It Adds |
| --- | --- | --- | --- | --- |
| G1 | **Central Park Chess & Checkers Pavilion** | `park`, `(485, -1045)` | **Easy** | Octagonal stone-and-brick open pavilion with 6 stone chess tables, wooden benches, skateable base steps, and warm park lanterns. |
| G2 | **Central Park Acoustic Bandstand** | `park`, `(595, -1125)` | **Medium** | Classic limestone & weathered copper curved concert shell overlooking a lawn, with low stage ledges and flanking stone planters. |
| G3 | **East River Chess & Overlook Terrace** | `east`, `(1898, -190)` | **Easy** | Stone promenade pocket terrace along the East River railing with inlaid chess tables, binoculars, benches, and warm globe lanterns. |
| G4 | **Hudson Pier Bait Shack & Fishing Deck** | `shore`, `(-540, 195)` | **Easy** | Weathered timber bait-and-tackle kiosk on Green Pier with hand-painted sign, crates, cooler boxes, and pier lanterns. |
| G5 | **Palisade Cliffside Scenic Overlook** | `jersey`, `(-1395, -360)` | **Easy** | Stone-walled Hudson River skyline viewing terrace off Boulevard East with coin binoculars, wooden benches, and a `"MANHATTAN SKYLINE"` plaque. |
| G6 | **Boulevard East Chrome Diner** | `jersey`, `(-1455, -210)` | **Medium** | Classic 1950s Jersey stainless-steel & burgundy neon roadside diner (`"PALISADE STAR DINER — OPEN 24 HRS"`) with warm glowing windows and parking bollards. |
| G7 | **Hell's Kitchen Corner Flower & News Kiosk** | `block`, `(96, 18)` | **Easy** | Vibrant sidewalk awning stall bursting with autumn flower buckets, stacked newspapers, and warm string light. |
| G8 | **Garment District Loading Dock & Rail Spot** | `block`, `(210, 570)` | **Easy** | Concrete loading dock ledge, yellow safety bollards, stacked fabric crates, and a grindable steel handrail. |

### Completed vignettes

All 35 entries registered in `src/world/ext/vignettes_registry.inc`:

| Group / Zone | Completed Slugs |
| --- | --- |
| **Central Park (`VZ_PARK`)** | `last_move` (`(484, -1039)` — chess tables & bronze memorial; *shift G1 pavilion anchor if adding nearby*). |
| **North Manhattan (`VZ_NORTH`)** | `north_point`, `anglers_landing`, `northwood_lookout`. |
| **South / Battery / Harbor (`VZ_SOUTH`, `VZ_SHORE`, `VZ_EAST`)** | `south_breakwater` (`VZ_SHORE`), `ginkgo_point` (`VZ_EAST`), `battery_point`, `battery_skate`, `liberty_island`. |
| **NJ Waterfront, Tunnel & Industrial (`VZ_JERSEY`)** | `night_shift`, `palisade_shaft`, `hudson_chemicals`, `cold_storage`, `bergen_steel`, `precast`, `meadow_scrap`, `cargo_transfer`, `fuel_rack`, `rail_transfer`, `freight_line`, `melting_shop`, `box_depot`, `reclamation`, `batch_yard`, `turnpike_dispatch`. |
| **Ocean City & Casino City (`VZ_JERSEY`)** | `ocean_city_boardwalk`, `casino_gateway`, `casino_arcade`, `casino_skate`, `hudson_vista`, `imperial`, `royal_mariner`, `golden_cavalier`, `starlight_theatre`, `lucky_seven`. |

---

## 4. One-Line Fall 2002 NYC Storefront Shops (`shops_ext.inc`)

Add any of these in 10 seconds with `python3 tools/gridlock_kit.py scaffold shop ...` (21 extension shops are already registered in `src/world/ext/shops_ext.inc` across Hell's Kitchen, Midtown, Theater, Garment, Lantern Market, and Casino Arcade; none of S1–S10 below are added yet):

| # | Shop Name | Subtitle | Interior | Vibe |
| --- | --- | --- | --- | --- |
| S1 | `WEST SIDE ESPRESSO` | `CAPPUCCINO * PASTRIES * CANNOLI` | `c` | Dark roast brown & cream awning |
| S2 | `MIDTOWN OPTICAL` | `EYE EXAMS * FRAMES * CONTACTS` | `n` | Clean navy & white crisp Helvetica |
| S3 | `PAGER & CARD STOP` | `CALLING CARDS * PREPAID * REPAIRS` | `n` | Bold orange & royal blue 2002 telecom |
| S4 | `BLUE NOTE CELLAR` | `LIVE JAZZ NIGHTLY * 2 DRINK MIN` | `b` | Deep midnight blue & brass gold |
| S5 | `SPEEDY MESSENGER` | `BIKE COURIER * RUSH MANHATTAN` | `s` | Taxi yellow & charcoal stencil |
| S6 | `PARK AVE CLEANERS` | `DRY CLEANING * TAILORING * PRESS` | `w` | Forest green & cream classic serif |
| S7 | `47TH ST JEWELERS` | `WATCHES * DIAMONDS * CASH PAID` | `n` | Deep burgundy & gold Copperplate |
| S8 | `TACO EXPRESS 24H` | `TACOS * BURRITOS * HORCHATA` | `c` | Warm terracotta & marigold |
| S9 | `GOTHAM BOOKS` | `USED * RARE * OUT OF PRINT` | `s` | Warm forest green & parchment |
| S10 | `EMPIRE HOBBY` | `MODELS * TRAINS * R/C CARS` | `s` | Classic red & cream Rockwell slab |

---

## 5. World improvement plan

Give each neighborhood a recognizable street scene and a reason to return. Favor places players can enter, climb, skate through, photograph or use for a job. Keep the setting in October 2002.

The five highest-value projects are the industrial waterfront, usable shops, emergency service jobs, everyday traffic variety and a working subway. Start with the smaller pieces that make those projects possible.

### Suggested release order

| Phase | Scope | What players gain |
| --- | --- | --- |
| 1. Street life | Aim for 10 landmarks, 20 vignettes, 25 storefronts and 12 road vehicles. Detail the airports and waterfront. | Recognizable neighborhoods, new shortcuts and more varied traffic |
| 2. Activities | Expand the industrial district, open shops, add emergency jobs, boat and aircraft events, photography, customization, races and stunts. | Reasons to revisit existing locations and earn permanent rewards |
| 3. Infrastructure | Stage the subway, Hudson tunnel, freight trains and helicopters. Consider an East River expansion later. | New ways to cross the city and explore above and below street level |

These are proposals. Use the existing registries for standalone scenery, storefronts and vehicles. Working interiors, missions, vehicle mechanics, destruction and transit may need separately authorized engine work. Recheck placement with the toolkit before building. Run the relevant verification and inspect the contact sheets for each addition.

### First five sites

All five sites are built. Delivery jobs and patient transport remain proposals for the activities phase.

| ID | Block | Destination | Gameplay opportunity |
| --- | --- | --- | --- |
| L5 | A11, 41 | Metropolitan bus depot and rooftop court | Drive through the service bays, then skate the apron or reach the roof |
| L4 | A9, 48 | Ninth Avenue produce market and chrome diner | Weave between stalls and grind the market ledge |
| L1 | A5, 52 | Waterfall pocket park | Link granite ledges through a quiet midblock shortcut |
| L15 | A3, 37 | Metropolitan General Hospital | Drive through the covered emergency bay between 37th and 38th |
| L16 | A2, 37 | East Side steam and electricity plant | Follow service lanes under pipes and use the stacks to navigate |

### Neighborhood character

- **Hell’s Kitchen** — Connect graffiti-covered alleys to rooftops with exterior stairs. Add fenced courts, open repair bays, a boxing gym, Irish pubs, butchers and diners. Vary residential facades with laundry, satellite dishes and window air conditioners.
- **Midtown East** — Build around the hospital and power plant. Add landscaped apartment courts, a diplomatic row with flags and guard booths, a pedestrian overpass and riverside fishing spots.
- **Garment District** — Put fabric wholesalers, freight elevators, visible sewing rooms, loading docks and rolling garment racks along delivery routes. Add double-parked vans, scaffolding, industrial signs and steam vents.
- **Midtown** — Add an Art Deco cinema with changing marquees, a department store, a classical courthouse, an accessible grand hotel lobby and a rooftop restaurant. Use the existing East Side Clocktower as a navigation and photo landmark. Explore a climbable construction crane.
- **Central Park** — Build on G1 and G2 with a carousel, carriage rides, a zoo entrance, bronze statues with named plaques, a stone underpass and leaf piles that scatter under wheels.
- **Waterfront and airfields** — Playable small watercraft (`jetski`, `runabout`, `skiff`, `sailboat`, `rowboat`), Hudson/NJ marinas, upgraded airfields with hangars, ground support vehicles (`fueltruck`, `airtug`), flight side quests, **Liberty Island** (`vig_liberty_island.inl`), and **Ocean City Boardwalk** (`vig_ocean_city_boardwalk.inl`) are **`[DONE]`**. Next: expand G4 with a fishing pier, seafood restaurant, lighthouse, dry dock, boat repair yard, and coin binoculars; detail the old rail gantries.
- **Completed district expansions** — **`[DONE]`** North Manhattan (`DS_HAMILTON`, `DS_NORTHWOOD`, Hamilton Hall, north vignettes), South Manhattan to 24th St & Battery Point (`DS_LANTERN`, `DS_FREIGHT`, `DS_SOUTH`, `DS_BATTERY`, Jade Court, South Banks Plaza, Battery skatepark), **Palisade under-river tunnel** (`kit_tunnel.inl`, `lm_jersey_tunnel.inl`, `vig_palisade_shaft.inl`), **Casino City on the Palisades** (`casino_city.inl`, `casino_blocks.inl`, `casino_hotel.inl`), **Palisade Heights Golf Club** (9-hole course west of Casino City, clubhouse, driving range, practice green, electric golf cart `VK_GOLFCART`, golf game `ft_golf.inl`, and populated golfers), and **Metro / Subway** (Line A Broadway Local & Line B 42 St Crosstown, `docs/METRO.md`, `ft_metro.inl`).

### Palisade industrial waterfront

The connected NJ industrial waterfront is now built with the reusable `industrial_kit.inl` (Port Palisade weigh station & gate, Bergen Iron & Foundry sawtooth factory, Palisade Air Cargo bays, Hudson Fuel Terminal, Palisade Aggregate quarry, and Con-Power Station 37 East River fuel barge wharf) while preserving Lorraine’s drop-off and River Road access.

Remaining proposals for the yard:
1. Add a scrap yard with a car crusher, cargo loaders, and a dockworkers’ diner alongside container shortcuts and dedicated BMX/truck lines.
2. Bring in night shifts under floodlights, freight tracks, and a moving locomotive. Use the yard for pursuits, drifting, stunt jumps, and smuggling jobs.

## 6. Shops, side missions and rewards

### Usable storefronts

Start with reusable interiors and a clear reason to enter each one. The storefront registry supplies the visual identity. Purchases, services and progression need gameplay support.

| Place | Player action |
| --- | --- |
| Pizza counter, hotel | Restore health or sleep to advance time |
| Clothing store, barber | Change outfits or hairstyles |
| Record shop, arcade | Unlock music or play cabinet games |
| Camera shop, one-hour photo lab | Buy film and develop a roll for the gallery |
| Bike shop, garage | Customize a BMX, repair a car or fit upgrades |
| Pawn shop | Sell recovered goods |
| Internet café, payphone | Find job listings or answer anonymous calls |

### Repeatable jobs

Give each series escalating challenges, personal bests and a permanent reward. Start with the existing ambulance, boats and aircraft.

| Job | Objective |
| --- | --- |
| Metro EMS | Reach patients and deliver them to the emergency bay against the clock |
| Engine 48 | Take a pumper to fires around Manhattan |
| Special Delivery | Choose a van, scooter or BMX for timed drops |
| Repo Man | Recover designated vehicles with a tow truck |
| Night Shift | Finish a garbage route before sunrise |
| Harbor Patrol | Rescue swimmers and intercept smugglers |
| Air Courier | Fly packages between Hudson Municipal and Palisade Airfield |
| Flight School | Complete slaloms, precision approaches and landing tests |
| River Rats | Race jet skis and speedboats through marked river courses |
| Paparazzi | Photograph visiting celebrities and unusual street events |
| Gone in 60 Blocks | Deliver rare vehicles intact |
| Pizza Panic | Deliver orders before they get cold |
| Last Train Home | Complete a timed courier run through subway stations |
| Stunt School | Practice drifting, precision jumps and two-wheel driving |

### Exploration challenges

Keep the existing 60 skate tapes. Pilot photography first using a disposable camera, the existing one-hour photo storefront and a gallery of developed prints. Counts below are suggested targets.

| Challenge | Target | Reward |
| --- | ---: | --- |
| Historic photo locations | 30 | Gallery and photo filters |
| Graffiti spots | 40 | Clothing and spray designs |
| Lost subway tokens | 25 | Free subway travel |
| Hidden vehicle parts | 20 | Custom car |
| Rooftop flags | 20 | Special BMX |
| Under-bridge flights | 10 | Aircraft paint |
| Hidden packages | 50 | Cash and safehouse supplies |
| Rare vehicle sightings | 25 | Collector’s garage |

## 7. Traffic and street activity

### Everyday fleet

Prioritize twelve additions. Reuse section 2 designs where indicated.

| Group | Vehicles | Suggested behavior |
| --- | --- | --- |
| Public services | Fire pumper V6 `[DONE]`, sanitation truck V12, postal van V1 `[DONE]`, school bus | Emergency response, dawn collection, mail rounds and school hours |
| Commercial | Tow truck V8, delivery step van, armored truck V7, news van V2 | Breakdown calls, loading zones, bank stops and major incidents |
| Neighborhood | Pickup V11 `[DONE]`, wagon V5 `[DONE]`, minivan, ice cream truck V3 | Worksites, NJ family traffic and occasional vendor stops |

Later candidates include a forklift, riding mower, stretch SUV limousine, street sweeper, cement mixer, dump truck, car transporter, bulldozer, police and passenger helicopters, drivable tugboat and passenger ferry (`heli` and `golfcart` are `[DONE]`). Hide rare parked vehicles at particular locations and times.

### Everyday details

- **Weather and wildlife** — Windblown newspapers and leaves, pigeons scattering, dog walkers, umbrellas in rain and steam rising from manholes.
- **People at work** — Deliveries, active construction crews, buskers, portrait artists, cab pickups, dawn garbage rounds and district-specific crowds by hour.
- **Incidents** — Local traffic backups, responding police and ambulances, news vans and parked car alarms.
- **October 2002** — Halloween decorations, fictional movie posters and advertising, televisions glowing in apartment windows, occasional ringing payphones and distant trains.

### Destruction and physical reactions

Extend existing prop reactions such as hydrant geysers, glass shards and electrical sparks.

- Spill fruit, newspapers, envelopes, cans and coins from stands, boxes, vending machines and parking meters. Burst garbage bags and splinter wooden crates.
- Break shop windows and trigger alarms. Let bus shelters and selected scaffold sections collapse.
- Add leaking water towers, extinguisher clouds and transformer failures that briefly darken nearby streets.
- Keep loose debris temporary and cap nearby physics work on Android. Check that broken props leave routes and mission entrances usable.

## 8. Transit and crossings

### Subway (`[PARTIAL — Lines A & B DONE]`)

- **`[DONE]` Lines A & B**: Broadway Local (yard to Battery Point) and 42 St Crosstown (12 Av to 1 Av) are built with tiled mezzanines, street stairs, rideable trains with walkable interiors, destructible train fittings/panes, and underground passenger life (`docs/METRO.md`, `src/core/metro_map.inl`, `src/gameplay/ext/ft_metro.inl`).
- **Open**: Line C (Lexington), station-to-station courier jobs, underground pursuits, and lost-token exploration challenges.

### Hudson tunnel `[DONE]` and future bridge

- **`[DONE]` Palisade under-river road tunnel**: Built in `src/world/kit_tunnel.inl`, `src/world/ext/lm_jersey_tunnel.inl`, and `src/world/ext/vig_palisade_shaft.inl` (with widened deck, divider caps, dry road, underground combat, and Caisson skate park). Future polish can add toll booths, maintenance passages, and echoing traffic.
- **Open**: East River bridge when a Queens-inspired destination is in scope. Check shore approaches, navigation clearance, and traffic routing before selecting the crossing.

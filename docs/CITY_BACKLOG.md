# GRIDLOCK '02 — Curated City Expansion Backlog

A pre-vetted catalog of **Fall 2002 NYC** landmarks, vehicles, street vignettes, and storefront shops ready to hand directly to **GLM**, **Helium**, or any coding agent.

Every landmark block in section 1 has been verified **conflict-free** via `python3 tools/gridlock_kit.py check-block <AV> <ST>` (no overlap with built-in `BK_*` landmarks, Broadway cuts, the 57th St bridge viaduct, missions, refuges, pickups, or tapes).

---

See the [world improvement plan](#5-world-improvement-plan) for priorities, neighborhood ideas, side missions and infrastructure proposals.

## How to Use This Backlog with GLM / Helium

Copy the **Prompt** from any item below and paste it to your AI model. Because `AGENTS.md`, `.agents/skills/`, and `tools/gridlock_kit.py` are in the repo, the model will automatically scaffold, build, audit, and render a PNG contact sheet.

---

## 1. Midtown & Hell's Kitchen Landmarks

| # | Idea | Verified Block | District | Difficulty | Key Visual & Gameplay Hooks |
| --- | --- | --- | --- | --- | --- |
| L1 | **Paley Waterfall Pocket Park** | `A5, 52` (5th–Mad, 52nd–53rd) | Midtown | **Easy** | Tiny lush midblock granite waterfall oasis with cafe umbrellas, locust trees, skateable ledges, flanked by two classic limestone office buildings. |
| L2 | **The Literary Hotel (Algonquin-style)** | `A6, 44` (6th–5th, 44th–45th) | Midtown | **Easy** | 12-story Beaux-Arts red brick & cream terracotta boutique hotel with burgundy entrance canopy, brass blade sign, flanked by Theater/Midtown clubhouses. |
| L3 | **57th St Art & Music Gallery Row** | `A6, 57` (6th–5th, 57th–58th) | Midtown | **Easy** | Elegant pre-war limestone art galleries & piano showrooms across from Carnegie Hall, with arched windows, black canopies, and granite display steps. |
| L4 | **Ninth Ave Market & Corner Diner** | `A9, 48` (9th–8th, 48th–49th) | Hell's Kitchen | **Easy** | Vibrant Hell's Kitchen open-air produce awning market, classic stainless-steel corner diner with warm neon sign, and pre-war brick walk-ups. |
| L5 | **Hell's Kitchen Bus Garage & Rooftop Court** | `A11, 41` (11th–10th, 41st–42nd) | Hell's Kitchen | **Easy** | Industrial brick-and-corrugated-steel transit depot with wide roll-up bays, concrete skate apron, jersey barriers, and floodlights. |
| L6 | **11th Ave Auto Row & Vintage Showroom** | `A11, 48` (11th–10th, 48th–49th) | Hell's Kitchen | **Easy** | Art Deco white terracotta dealership facade with large glass showroom bays, rooftop neon dealer sign, and open service courtyard. |

### Completed landmarks

| ID | Landmark | Block |
| --- | --- | --- |
| L7 | The Kingswell Grand | `APARK, 49` |
| L8 | Daily Globe | `A3, 42` |
| L9 | Tudor Overlook | `A2, 42` |
| L10 | Diamond Arcade | `A6, 47` |
| L11 | East Side Clocktower & Bank Hall | `A3, 48` |
| L12 | Engine 48 Firehouse & Clinton Pocket Plaza | `A10, 48` |
| L13 | Atlantic Crown | `A6, 51` |
| L14 | Manhattan Broadcast Tower | `A11, 46` |

### Ready-to-Paste Prompts (Landmarks)
- **Easy (`L1`)**: *"Follow `.agents/skills/gridlock-add-landmark/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to build **Paley Waterfall Pocket Park** (`paley_plaza`) on verified block `A5, 52`: a sunlit mid-block waterfall pocket plaza with granite skate ledges, autumn trees, and cafe umbrellas, flanked on east and west by two classic 1960s Midtown limestone/glass buildings. Run `python3 tools/gridlock_kit.py verify --landmark paley_plaza` and fix any issues."*

---

## 2. Fall 2002 NYC Vehicles

| # | Vehicle | Base Chassis | Difficulty | Visual & Gameplay Flavor |
| --- | --- | --- | --- | --- |
| V1 | **Metro Post Mail Van** (`mailvan`) | `van` | **Easy** | Crisp white boxy postal step-van with navy & crimson horizontal stripes, `"METRO POST * US MAIL"` decals, right-side sliding door look, work-hours boost. |
| V2 | **Channel 9 Live News Van** (`newsvan`) | `van` | **Easy** | White/navy/gold `"CITY NEWS 9 * LIVE TRUCK"` van with roof-mounted parabolic satellite dish, telescoping mast, and rooftop amber beacon. |
| V3 | **Chiller's Ice Cream Truck** (`icecream`) | `van` | **Easy** | Cream & sky-blue striped vending truck with side serving window awning, giant rooftop soft-serve cone sculpture, `"CHILLER'S SOFT SERVE"` sign. |
| V4 | **Checker Classic Cab** (`classic_cab`) | `sedan` | **Easy** | Retro 1980s yellow cab with classic black-and-white checkered waist band, chrome bumpers, vintage roof medallion, rare nostalgic Midtown spawn. |
| V5 | **Suburban Woodie Wagon** (`wagon`) | `suv` | **Easy** | Long-roof 1990s family station wagon with warm woodgrain side panels (`M_WOOD`), roof luggage rack, boosted spawn in Palisade Heights NJ & bridge. |
| V6 | **Metro Fire Engine (Engine 48 Pumper)** (`firetruck`) | `truck` | **Medium** | Glossy FDNY-style red pumper truck (`0xb3141b`) with white cab roof, chrome bumper, side hose reels, rooftop aluminum ladder, red/white lightbar, `hasSiren = true`. |
| V7 | **Armored Bullion Truck** (`armored`) | `truck` | **Medium** | Heavy dark-navy & steel riveted cash-transit truck (`"ATLAS ARMORED"`), barred slit windows, rear step, high mass (`6800 kg`), Midtown/Bank District boost. |
| V8 | **Midtown Tow Truck** (`towtruck`) | `truck` | **Medium** | Yellow/black `"BOROUGH TOWING 24HR"` flatbed/boom wrecker with amber roof lightbar, rear A-frame boom, and twin work floodlamps. |
| V9 | **Con-Power Utility Bucket Truck** (`bucket_truck`) | `truck` | **Medium** | Bright safety-orange & blue NYC utility truck with folded fiberglass cherry-picker boom on roof, side tool lockers, and amber beacon. |
| V10 | **90s Hell's Kitchen Street Coupe** (`street_coupe`) | `compact` | **Medium** | Low-slung tuned 90s hatchback/coupe with rear wing, twin exhausts, dark alloy wheels (`WPR_EXOTIC`), brisk handling, Hell's Kitchen & NJ night boost. |
| V11 | **Worksite Pickup Truck** (`pickup`) | `suv` | **Medium** | Classic boxy 90s pickup with open rear cargo bed, wooden bed crates & toolbox, rugged bumper, boosted in NJ, Piers, and Garment District. |
| V12 | **City Sanitation Compactor** (`garbagetruck`) | `truck` | **Hard** | White & forest-green `"DEPT. OF SANITATION"` heavy rear-loader compactor truck with angled hopper tail, boosted at night & early morning (`nightMult = 2.5f`). |

### Ready-to-Paste Prompts (Vehicles)
- **Easy (`V2`)**: *"Follow `.agents/skills/gridlock-add-vehicle/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to add **Channel 9 Live News Van** (`newsvan`, base `van`): white body with navy/yellow `"CITY NEWS 9 — EYEWITNESS LIVE"` decals, a roof-mounted white satellite dish + folded mast, and balanced Midtown/Theater traffic weights. Run `python3 tools/gridlock_kit.py verify --vehicle newsvan --asan`."*
- **Medium (`V6`)**: *"Follow `.agents/skills/gridlock-add-vehicle/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to add **Metro Fire Engine** (`firetruck`, base `truck`): Fall 2002 NYC crimson pumper truck with white cab top, chrome grille & bumper, side compartment hatches, rooftop aluminum extension ladder, `"ENGINE 48"` decals, and flashing siren lightbar (`hasSiren = true`). Run `python3 tools/gridlock_kit.py verify --vehicle firetruck --asan`."*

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

---

## 4. One-Line Fall 2002 NYC Storefront Shops (`shops_ext.inc`)

Add any of these in 10 seconds with `python3 tools/gridlock_kit.py scaffold shop ...`:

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

All five passed the block conflict check during the world review. The first three refer to existing entries in section 1. New sites still need layout and access checks.

| ID | Block | Destination | Gameplay opportunity |
| --- | --- | --- | --- |
| L5 | A11, 41 | Metropolitan bus depot and rooftop court | Drive through the service bays, then skate the apron or reach the roof |
| L4 | A9, 48 | Ninth Avenue produce market and chrome diner | Pick up delivery jobs and weave through stalls |
| L1 | A5, 52 | Waterfall pocket park | Link granite ledges through a quiet midblock shortcut |
| L15 | A3, 37 | Metropolitan General Hospital | Deliver patients to a clearly marked ambulance entrance |
| L16 | A2, 37 | East Side steam and electricity plant | Follow service lanes under pipes and use the stacks to navigate |

### Neighborhood character

- **Hell’s Kitchen** — Connect graffiti-covered alleys to rooftops with exterior stairs. Add fenced courts, open repair bays, a boxing gym, Irish pubs, butchers and diners. Vary residential facades with laundry, satellite dishes and window air conditioners.
- **Midtown East** — Build around the hospital and power plant. Add landscaped apartment courts, a diplomatic row with flags and guard booths, a pedestrian overpass and riverside fishing spots.
- **Garment District** — Put fabric wholesalers, freight elevators, visible sewing rooms, loading docks and rolling garment racks along delivery routes. Add double-parked vans, scaffolding, industrial signs and steam vents.
- **Midtown** — Add an Art Deco cinema with changing marquees, a department store, a classical courthouse, an accessible grand hotel lobby and a rooftop restaurant. Use the existing East Side Clocktower as a navigation and photo landmark. Explore a climbable construction crane.
- **Central Park** — Build on G1 and G2 with a carousel, carriage rides, a zoo entrance, bronze statues with named plaques, a stone underpass and leaf piles that scatter under wheels.
- **Waterfront and airfields** — Expand G4 with a fishing pier, seafood restaurant, lighthouse, dry dock, boat repair yard and coin binoculars. Detail the old rail gantries. Give the runways distinct hangars, ground equipment and staffed dispatch desks. Reserve a green-patina harbor monument for a possible southern expansion.

### Palisade industrial waterfront

Expand the existing NJ export terminal around its cranes and containers. Preserve Lorraine’s vehicle drop-off and access to River Road.

1. Add sawtooth-roof brick factories, drive-through warehouses, loading platforms, container shortcuts and ramps. Test a continuous BMX line and a truck route through the yard.
2. Add oil tanks, overhead pipes, electrical substations, a scrap yard with a car crusher, a weigh station, cargo loaders and a dockworkers’ diner.
3. Bring in night shifts under floodlights, freight tracks and a moving locomotive. Use the yard for pursuits, drifting, stunt jumps and smuggling jobs.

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
| Public services | Fire pumper V6, sanitation truck V12, postal van V1, school bus | Emergency response, dawn collection, mail rounds and school hours |
| Commercial | Tow truck V8, delivery step van, armored truck V7, news van V2 | Breakdown calls, loading zones, bank stops and major incidents |
| Neighborhood | Pickup V11, wagon V5, minivan, ice cream truck V3 | Worksites, NJ family traffic and occasional vendor stops |

Later candidates include a forklift, riding mower, stretch SUV limousine, street sweeper, cement mixer, dump truck, car transporter, bulldozer, golf cart, police and passenger helicopters, drivable tugboat and passenger ferry. Hide rare parked vehicles at particular locations and times.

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

### Subway

1. Open four to six existing entrances into tiled mezzanines with turnstiles, ticket booths, station-specific ads and musicians. Charge a period fare of $1.50. Show trains arriving and departing and offer station-to-station travel.
2. Add rideable trains with walkable interiors, maintenance tunnels, abandoned platforms and hidden tokens.
3. Connect stations to courier jobs, underground pursuits and exploration challenges.

### Hudson tunnel and future bridge

Prioritize a road tunnel as the second Hudson crossing. Connect it to the existing bridge route to form a Manhattan–NJ driving circuit. Use tiled walls, sodium lamps, toll booths, ventilation buildings, emergency pull-offs, maintenance passages and echoing traffic. Design a pursuit route that remains playable in congestion.

Consider an East River bridge when a Queens-inspired destination is in scope. Check shore approaches, navigation clearance and traffic routing before selecting either crossing.

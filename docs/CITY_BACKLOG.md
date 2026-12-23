# GRIDLOCK '02 — Curated City Expansion Backlog

A pre-vetted catalog of **Fall 2002 NYC** landmarks, vehicles, street vignettes, and storefront shops ready to hand directly to **GLM**, **Helium**, or any coding agent.

Every landmark block below has been verified **conflict-free** via `python3 tools/gridlock_kit.py check-block <AV> <ST>` (no overlap with built-in `BK_*` landmarks, Broadway cuts, the 57th St bridge viaduct, missions, refuges, pickups, or tapes).

---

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
| L7 | **The Astoria Grand Hotel (Waldorf-style)** | `APARK, 49` (Park–Lex, 49th–50th) | Midtown East | **Medium** | Full-block 1931 twin-tower Art Deco limestone landmark with symmetrical silver-crowned twin spires, grand Park Ave marquee, and warm brass sconces. |
| L8 | **The Daily Globe Building (Daily News-style)** | `A3, 42` (3rd–2nd, 42nd–43rd) | Midtown East | **Medium** | Iconic stripped-Art-Deco white-brick vertical-striped skyscraper with dramatic setbacks, carved stone entrance frieze, and recessed plaza steps. |
| L9 | **The Tudor Overlook (Tudor City-style)** | `A2, 42` (2nd–1st, 42nd–43rd) | Turtle Bay | **Medium** | Red-brick Tudor Revival apartment towers with stone gothic gables, elevated pocket garden park overlooking the East River / World Council. |
| L10 | **The Diamond Arcade** | `A6, 47` (6th–5th, 47th–48th) | Midtown | **Medium** | Bustling 47th St jewelry exchange block with ornate gilded archways, street clock monument, blade signs, and narrow mid-block arcade passage. |
| L11 | **East Side Clocktower & Bank Hall** | `A3, 48` (3rd–2nd, 48th–49th) | Midtown East | **Medium** | Classical limestone bank rotunda with fluted columns and grand steps paired with a stepped 1920s clocktower rising behind it. |

### Ready-to-Paste Prompts (Landmarks)
- **Easy (`L1`)**: *"Follow `.agents/skills/gridlock-add-landmark/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to build **Paley Waterfall Pocket Park** (`paley_plaza`) on verified block `A5, 52`: a sunlit mid-block waterfall pocket plaza with granite skate ledges, autumn trees, and cafe umbrellas, flanked on east and west by two classic 1960s Midtown limestone/glass buildings. Run `python3 tools/gridlock_kit.py verify --landmark paley_plaza` and fix any issues."*
- **Medium (`L7`)**: *"Follow `.agents/skills/gridlock-add-landmark/SKILL.md` and `docs/ATMOSPHERE_AND_STYLE.md` to build **The Astoria Grand Hotel** (`astoria_grand`) on verified block `APARK, 49`: a full-block 1931 Art Deco limestone hotel with twin stepped spires, a grand Park Ave bronze canopy, warm entrance lights, and crisp `THE ASTORIA GRAND` signage. Verify with `python3 tools/gridlock_kit.py verify --landmark astoria_grand`."*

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

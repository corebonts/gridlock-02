# GRIDLOCK '02 (Android)

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, cross the bridge into New Jersey, or take off from Hudson Municipal or Palisade Airfield. There are nineteen story jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

## Credits

GRIDLOCK '02 was originally created as a single-file C++ game for [Bijan Bowen](https://www.youtube.com/@Bijanbowen)’s Claude Opus 5.6 test ([upstream](https://github.com/OminousIndustries/gridlock-02)). It procedurally generates the streets, landmarks, vehicles, people, sound effects, and music at startup.

This fork targets **Android (ARM64 OpenGL ES 3.2 + AAudio)** and **Linux (headed SDL2 + headless Mesa EGL OpenGL ES 3.2)** natively, splitting the source into modular files under [`src/`](src/) for ongoing feature development. See [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) for bundled font and library licenses.

## Downloads

Grab the latest pre-built binaries directly from GitHub Releases (automatically built and smoke-tested on every push to `main`):

- **Android (ARM64 APK):** [gridlock-02-arm64.apk](https://github.com/corebonts/gridlock-02/releases/latest/download/gridlock-02-arm64.apk)
- **Linux (x86_64 single-file binary):** [gridlock-02-linux-x86_64](https://github.com/corebonts/gridlock-02/releases/latest/download/gridlock-02-linux-x86_64) (`chmod +x gridlock-02-linux-x86_64 && ./gridlock-02-linux-x86_64`)
- **All releases:** [GitHub Releases](https://github.com/corebonts/gridlock-02/releases)

## Features

- **Native ARM64 AOT + OpenGL ES 3.2 renderer**: Compiled with Android NDK Clang (`-O3 -march=armv8.2-a+fp16+dotprod -flto=thin -static-libstdc++`, 16 KB page-aligned) with full shaders, cascaded shadows, planar puddle reflections, SSAO, bloom, Adreno TBDR optimizations, and dynamic resolution scaling.
- **AAudio low-latency sound engine**: Procedural SFX, engine audio, and radio stations mixed in real time.
- **Gamepad-first UX**: Auto-detects connected controllers and dynamically switches all HUD keycaps, mission hints, control sheets, and menu prompts between gamepad and keyboard/mouse.
- **Auto-show/hide Touch OSD**: Touching the screen during gameplay smoothly reveals a multi-touch virtual gamepad (floating left thumbstick, drag-to-look camera, and context-aware action buttons for on-foot, vehicles, BMX, skateboard, and replay); pressing any gamepad button or moving a stick immediately hides it.
- **THPS-style skating & trigger vehicles**: On skateboards, you auto-cruise at constant speed, hold `A` to crouch & speed up (release to ollie), and brake/stop with `LT` or Left Stick Down. On cars, motorcycles, and BMX, `RT` / `LT` handle acceleration and braking, keeping Left Stick Y free for wheelie/manual balance and air flips.
- **Flyable Fall 2002 aircraft & paragliding**: Three planes — the easy Hudson 172 trainer, nimble Falcon S-300, and rocket-armed Viper F-16A — operate from Hudson Municipal on the Manhattan waterfront and Palisade Airfield in New Jersey, with hangars, ground support vehicles (`Fuel Tanker`, `Air Tug`), and flight side quests. You can bail out mid-air (leaving unmanned planes to crash) or deploy a paraglider when jumping off skyscrapers and high drops (see **Controls → Flying & Paragliding**).
- **Playable watercraft & marinas**: Five player-scaled boats (jet ski, runabout, skiff, sailboat, and rowboat) launch from Hudson Boat Basin, NJ Palisade Marina, the northern NJ cove, and Central Park Pond with 3D harbor swells and waves.
- **Structural damage & sandbox mayhem**: Damage starts at the point of impact — blasts from the Viper jet, handheld Viper rocket launcher (with optional gamepad free aim and police helicopter lock-on), satchel charges, and NYC gas/steam mains can breach walls, expose floors, or bring down unsupported sections. Falling panels, beams, and columns can hit the player and vehicles, while landmark cores and the Hudson Bridge roadway stay intact. Action replays capture jet strikes and building collapses with clip browsing.
- **Dynamic weather & expanded districts**: Includes an `AS IT COMES` dynamic weather cycle, northern Manhattan blocks (`Lincoln Arts Plaza`, `North Gallery`), and a connected NJ industrial waterfront (`Port Palisade`, `Bergen Iron & Foundry`, `Palisade Air Cargo`, `Hudson Fuel Terminal`, `Palisade Aggregate`).
- **33rd Street & Palisade Under-River Tunnel**: 33rd Street runs from the warehouse docks at Hudson Freight to Lantern Market, a three-block Asian market district of restaurants, produce stalls and record shops between Fifth and Lexington. The twin-bore **Palisade Tunnel** connects 33rd Street / 11th Ave beneath the Hudson River directly to the NJ South Port industrial waterfront (River Rd & South Cliff Rd), complete with emergency cross-passages, Maintenance Bay 4, a dewatering pump room, service tunnel, hidden secret tape, and **The Caisson** underground DIY skate park. Look for the beacon on the South Breakwater and the footbridge to Ginkgo Point on the East River.
- **Southern Manhattan** adds 77 playable blocks from 33rd to 24th Street. Visit Jade Court on Madison at 30th, drive through the Pacific Imports depot on West 31st, or follow Seventh Avenue to the Battery Promenade loop. The waterfront paths meet at the mariners’ memorial, and boats can round Battery Point between the Hudson and East River.
- **Performance options** (in **Options**, saved to `save.txt`):
  - **Show FPS**: Live FPS, frame time (`ms`), and dynamic render scale overlay.
  - **FPS limit**: `30`, `40`, `60` (default), `90`, `120`, or `UNLIMITED` (vsync off), with precision frame pacing and per-target GPU budgets.

## Source Layout

The game is organized into modular files under [`src/`](src/) compiled as **6 parallel cached translation units** (`core.o`, `audio_dsp.o`, `world_kit.o`, `characters.o`, `vehicle_art.o`, and `gridlock.o`) with automatic `-MMD -MF` header-dependency tracking:

```text
src/
  gridlock.cpp          # Main gameplay/UI/host translation unit
  core/                 # core.h/core.cpp + math, GLES 3.2 renderer/shaders, signage, road map
  world/                # world_kit.h/world_kit.cpp (cached TU: props, blocks, landmarks, bridge/NJ)
                        # + world_types.h, world_stream.inl (tile streaming & EventBus),
                        #   destruction.inl, structure.inl, fracture_geometry.inl, fracture_runtime.inl
                        # + ext/ (1-file landmark/shop/vignette registries, land_kit.inl, airfield.inl,
                        #   industrial_kit.inl, world_ext_api.h, lm_*.inl, vig_ext_api.inl)
  entities/             # characters.h/characters.cpp (cached TU: skeletons, outfits, clips)
                        # vehicle_types.h/vehicle_art.cpp (cached TU: procedural car & bike meshes)
                        # + vehicles.inl (garage, hero, fx, ragdoll)
                        # + ext/ (1-line vehicle registry, veh_ext_api.h, veh_*.inl, airframe.inl, watercraft.inl)
  audio/                # audio_dsp.h/audio_dsp.cpp (cached TU: SFX, synth, radio, mixer)
                        # + audio.inl (game audio hooks & Ears)
  gameplay/             # driving/crash/bikes, AI drivers, street life, police, skating,
                        # player, replay/camera, traffic, places/pickups, missions,
                        # airports/flight, marinas/boating
  ui/                   # 2D SDF Ink renderer, HUD, city plan/minimap, saves, front end, loading_preview.h
  app/                  # game loop & frame pacer
android/
  jni/                  # Android EGL/JNI host, Touch OSD, GLES/CG/AAudio compat layers
  app/                  # Java Activity, manifest, launcher icons, bundled fonts
  build.sh / deploy.sh  # Parallel incremental AOT/dev build and adb deploy scripts
linux/
  compat_gl.h           # Dynamic GLES 3.2 / EGL loader (zero -dev packages required)
  compat_audio.h        # Dynamic SDL2 float audio driver + offline headless mixer pump
  linux_main.cpp        # Unified headed (SDL2) + headless (Mesa EGL Pbuffer) host & smoke test
  flight_checks.inl     # Headless flight, paraglider, rocket & aircraft verification suite
  build.sh              # Parallel incremental dev/release/ASan+UBSan Linux build script
```

## Build & Deploy

### Android (AOT)

Requires Android SDK (`build-tools;36.0.0`, `platforms;android-36`, `ndk;28.2.13676358`), JDK 11+, Python 3, and `adb`.

```sh
./android/build.sh           # Release ARM64 AOT (-O3 -flto=thin) -> android/build/gridlock-02-arm64.apk
./android/build.sh --dev     # Fast incremental dev build (-O1, no LTO, skips unchanged TUs/Java/res)
./android/build.sh --clean   # Wipe cached .o files for the selected mode before building
./android/deploy.sh          # Release build, adb install, full ART AOT compile, and launch
./android/deploy.sh --dev    # Fast dev build, adb install, and launch (skips ART AOT)
```

Progress is saved in `Android/data/com.gridlock02.app/files/save/save.txt`.

### Android destruction benchmark

`python3 tools/benchmark_destruction.py /tmp/gridlock-bench` builds an isolated release APK in a new directory. Its package is `com.gridlock02.fracturebench`, with its own save directory. The script only builds the APK.

On launch, the benchmark warms up and renders four 300-frame phases from the same Midtown camera at a fixed height of 640 pixels. Pass `--adaptive` to use the normal Android dynamic resolution settings. The phases cover an intact street, one rocket, a sustained barrage and recovery. The `GridBench` log reports average FPS, the slowest 60-frame window, 95th-percentile frame interval, fracture cuts, peak moving pieces and pending updates. Pending updates include both queued changes and work in flight.

The game models supports only for damaged structures. The mobile solver simulates up to 96 moving pieces at once, or 40 in lite mode. During large failures it samples exposed surfaces across the falling floors. Heavy pieces can settle into pooled solid rubble away from essential routes. Damage clears after the player leaves the area and looks away. It is never written to saves.

### Linux (Headed & Headless / ASan)

Requires only `g++` (or `clang++`) and Python 3 to build — **no `-dev` packages needed** (loads `libEGL.so.1` and `libSDL2-2.0.so.0` dynamically at runtime). The 4 bundled fonts are embedded directly into the executable, making `linux/build/gridlock` a **single-file portable binary**.

```sh
./linux/build.sh             # Fast incremental dev build (-O1) -> linux/build/gridlock
./linux/build.sh --release   # Optimized single-file Linux build (-O3)
./linux/build.sh --asan      # AddressSanitizer + UBSan build -> linux/build/gridlock-asan

# Headed desktop play (Wayland/X11 via SDL2 + OpenGL ES 3.2; lower --scale for integrated GPUs)
./linux/build/gridlock --width 960 --height 540 --scale 0.6

# Headless Mesa EGL smoke test (no display needed) + optional screenshot
./linux/build/gridlock --headless --smoke-test --screenshot /tmp/frame.ppm
./linux/build/gridlock-asan --headless --smoke-test

# Local breaches, landmark cores, bridge driving, impacts, rubble and replay
./linux/build/gridlock --headless --test-destruction --out-dir /tmp/gridlock-destruction
./linux/build/gridlock --headless --check-replay
```

Progress is saved in `~/.local/share/gridlock-02/save.txt`.

## Controls

### Gamepad

| Input | On Foot | Driving / Moto / BMX | Skateboard |
| --- | --- | --- | --- |
| **Left Stick** | Analog walk / run | Analog steer; up/down for wheelie balance & air flips | Analog carve / spin; down to brake; up/down for manual balance |
| **Right Stick** | Camera look / aim | Camera look | Camera look |
| **RT / LT (R2 / L2)** | Fire / Aim (lock-on) | Analog gas / brake & reverse | Optional push / Brake (air: Method / Indy grab + flip modifiers) |
| **A (Cross)** | Jump / climb / vault | Handbrake / BMX bunny hop | Hold to speed up & crouch; release to ollie |
| **B (Circle)** | Crouch / sneak | Horn / siren (air: trick) | Heelflip (`LT+B`: Hardflip) |
| **X (Square)** | Punch / swing | Interact (air: trick) | Kickflip (`LT+X`: 360 Flip, `RT+X`: Impossible) |
| **Y (Triangle)** | Enter / steal vehicle | Exit vehicle | Step off / take nearby ride |
| **LB / RB** | Skateboard / Interact | Look back / Wheelie & manual | Bumper grab & Shove-it / Manual |
| **L3 / R3** | Sprint / Look back | Horn-siren / Look back | Manual / Step off board |
| **D-Pad** | Up/Down weapons, Left replay, Right camera | Up radio, Down camera, Left replay, Right flip car | Up music, Down camera, Left replay, Right reset |
| **Select / Start** | City map / Pause | City map / Pause | City map / Pause |

### Buying a home

Gold house icons on the city map show properties for sale. Hover for the price. Walk into the gold marker and press **E** (gamepad **X / Square**, touch **USE**) twice within five seconds to buy. Walk away to cancel. Lose any police pursuit first.

You keep your original apartment and every place you buy. Green houses unlock quick travel. Use the marker at any owned home to sleep six hours, restore health and make it your starting point when you continue.

| Property | Price |
|---|---:|
| Hell's Kitchen flat | $1,500 |
| 228 East 40th flat | $3,500 |
| Bergenline House | $6,000 |
| Palisade House | $9,500 |
| Lexington House | $15,000 |
| Ashford Hall | $24,000 |
| Fifth Avenue Court | $40,000 |

### Cold Front

After **Block Party**, choose **MU** for Murray, **R** for Ruth Vega at the Daily Globe, or **G** for Gus Marino at the Moonlight Diner. Hover over a contact on the city map to see the job and reward, then set a pin. Meet Ruth and Gus on foot. Pause and choose **Cancel Job** twice to leave a job between scenes.

Finish both investigations to unlock **9** at Manhattan Broadcast Tower. You can play either investigation and the crossover before or after **The Lot**. Check **Stats → Missions & Activities** for each storyline’s progress.

### Vehicle side jobs

In free roam, get behind the wheel and press **E** (gamepad **X / Square**, touch **USE**) to start a shift. Getting in alone leaves you off duty. Press the same button again to clock out and keep the cash you earned.

| Vehicle | Shift | How to earn cash |
| --- | --- | --- |
| Yellow cab | Taxi | Stop for a fare, then get the passenger to the destination on time. Collisions cost you tips. |
| Police car | Vigilante | Chase the marked suspect and box in or ram their car. |
| Van, mail van or box truck | Package delivery | Stop for a second at each marked pickup and drop-off before time runs out. |
| Engine 48 pumper | Firefighter | Park within 16 metres of the fire and hold the handbrake (**Space**, gamepad **A / Cross**, touch **DRIFT**) for four seconds to put it out. |

### Skitching

Skate up behind a driven car in the same direction at a similar speed. Tap **LB / E** (touch **TOW**) to grab its bumper. You can tap up to half a second early or hold as you approach. Steer left and right to keep your grip through turns.

Tap **LB / E** again (touch **DROP**) to coast away, brake with **LT / stick down / S** to slow down, or release a charged **A / Space** to ollie off. After letting go, press grab again for another ride.

### Keyboard & Mouse

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Grab or release a bumper while skating, talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

### Flying & Paragliding

Find **Hudson Municipal** on the Manhattan waterfront near West 42nd Street or **Palisade Airfield** off River Road in New Jersey. Follow the causeway to the three marked bays at the south end of either runway. The Hudson 172 is the easiest plane to learn. The Falcon S-300 turns faster and the Viper F-16A carries unlimited rockets.

| Action | Keyboard and mouse | Controller or touch |
| --- | --- | --- |
| Enter, exit, or bail out mid-air | F | Y |
| Accelerate / slow down | W / S | RT / LT |
| Turn | A / D | Left stick horizontal |
| Climb / dive | Down / Up arrow | Pull back / push forward |
| Brake | Space | A |
| Look around | Mouse | Right stick or drag |
| Fire Viper rockets | Hold left mouse | Hold RB |

Hold the accelerator for automatic takeoff, then pull back to climb over the skyline. Release the controls to level off and maintain speed. For landing, line up with the dashed centerline, slow down, and descend gently with wings level. Brake after touchdown. The fighter fires four rockets per second without reloading. Blasts can damage your own aircraft.

**Paragliding**: Bail out of an aircraft mid-air (`F` / `Y`) or jump from a skyscraper/high drop and press `Space` (`A` on gamepad) to deploy the paraglider. Bank with `A`/`D` (Left Stick), speed up with `W`, flare to land with `S` or `Space` (hold `A` on gamepad), or cut away mid-air with `F` (`Y`).

**Watercraft**: Board moored boats at Hudson Boat Basin, NJ Palisade Marina, the northern NJ cove, or Central Park Pond with `F` (`Y`). Steer and throttle like a car, sound the horn on motorboats with `H` (`B`), and step onto a dock or swim with `F` (`Y`).

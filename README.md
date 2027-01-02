<p align="center">
  <img src="docs/images/banner.jpg" width="100%" alt="GRIDLOCK ’02: Midtown Manhattan. Any set of wheels.">
</p>

# GRIDLOCK '02

New York City, fall 2002. You are Dex, with a skateboard, an apartment in Hell’s Kitchen and a whole city to get around in. Skate it, drive it, fly over it or knock pieces out of it.

GRIDLOCK '02 is a free open-world game for **Android** and **Linux**. The streets, buildings, vehicles, people, music and nearly all of the sounds are made by code when the game starts.

<p align="center">
  <a href="docs/images/skating.jpg"><img src="docs/images/skating.jpg" width="49%" alt="Dex kickflips past the shops at the block party in Hell’s Kitchen"></a>
  <a href="docs/images/night-cab.jpg"><img src="docs/images/night-cab.jpg" width="49%" alt="A yellow cab heads for the lights of Times Square on wet asphalt"></a>
  <a href="docs/images/flying.jpg"><img src="docs/images/flying.jpg" width="49%" alt="A jet over the Hudson piers with the Midtown skyline behind it"></a>
  <a href="docs/images/destruction.jpg"><img src="docs/images/destruction.jpg" width="49%" alt="Rockets tear the corner off a Midtown hotel"></a>
  <a href="docs/images/casino-city.jpg"><img src="docs/images/casino-city.jpg" width="49%" alt="Casino City in New Jersey at dusk"></a>
  <a href="docs/images/street-life.jpg"><img src="docs/images/street-life.jpg" width="49%" alt="New Yorkers playing chess in Central Park"></a>
</p>

**Download:** [Android (ARM64 APK)](https://github.com/corebonts/gridlock-02/releases/latest/download/gridlock-02-arm64.apk) · [Linux (x86_64)](https://github.com/corebonts/gridlock-02/releases/latest/download/gridlock-02-linux-x86_64) · [All releases](https://github.com/corebonts/gridlock-02/releases)

On Linux, make the file executable and start it: `chmod +x gridlock-02-linux-x86_64 && ./gridlock-02-linux-x86_64`. Both downloads are rebuilt and tested on every push to `main`.

## The game

**The city.** Manhattan runs from Battery Point to the northern headland, with Times Square, Central Park, the Hudson piers and a working underground metro in between. Take the bridge or the Palisade Tunnel to New Jersey for its docks, an airfield, the casinos, the Ocean City Boardwalk and the Palisade Heights Golf Club.

**Any set of wheels.** Drive cabs, muscle cars, buses, fire engines, motorcycles, golf carts and a BMX. There are planes, helicopters and boats out there too. Jump off a skyscraper and you can open a paraglider.

**Skateboarding.** Flip tricks, grabs, grinds, manuals and combos, on the street and in the skate parks. Grab the bumper of a passing car and let it tow you.

**Things to do.** Story jobs, street races, taxi fares, deliveries, fires to put out, suspects to chase, nine holes of golf and metro rides under Manhattan. Between them, look for stunt jumps, speed traps, smash boards and hidden tapes. Spend the money on a new home or a faster car, and change your clothes and your deck at home.

**Trouble.** Get noticed and the police come after you with patrol cars, roadblocks and a helicopter. Rockets and explosives punch holes in buildings, and enough damage brings parts of them down. Replay your best tricks, crashes and collapses from new camera angles.

**Street life.** New Yorkers hail cabs, argue, walk their dogs, play chess in the park and get out of your way, or don’t. Day turns to night, rain leaves puddles on the asphalt, and the radio plays while you drive.

Play with a gamepad, with keyboard and mouse, or on a touchscreen. The on-screen prompts follow whichever you use.

## Credits

GRIDLOCK '02 was created for [Bijan Bowen](https://www.youtube.com/@Bijanbowen)’s Claude Opus 5.6 test, as a single C++ file for macOS. The original is at [OminousIndustries/gridlock-02](https://github.com/OminousIndustries/gridlock-02). This fork brings it to Android and Linux and keeps building on the city.

Fonts, libraries and recordings are credited in [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md).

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

Gold house icons on the city map show properties for sale. Hover for the price. Walk into the gold marker and press **E** (gamepad **X / Square**, touch **USE**), then press it again to confirm. Walk away to cancel. Lose any police pursuit first.

You keep your original apartment and every place you buy. Green houses unlock quick travel. Use the marker at any owned home to sleep, restore health and make it your starting point when you continue.

### Cold Front

After **Block Party**, choose **MU** for Murray, **R** for Ruth Vega at the Daily Globe, or **G** for Gus Marino at the Moonlight Diner. Hover over a contact on the city map to see the job and reward, then set a pin. Meet Ruth and Gus on foot. Pause and choose **Cancel Job** twice to leave a job between scenes.

Finish both investigations to unlock **9** at Manhattan Broadcast Tower. You can play either investigation and the crossover before or after **The Lot**. Check **Stats → Missions & Activities** for each storyline’s progress.

### Vehicle side jobs

In free roam, get behind the wheel and press **E** (gamepad **X / Square**, touch **USE**) to start a shift. Getting in alone leaves you off duty. Press the same button again to clock out and keep the cash you earned.

| Vehicle | Shift | How to earn cash |
| --- | --- | --- |
| Yellow cab | Taxi | Stop for a fare, then get the passenger to the destination on time. Collisions cost you tips. |
| Police car | Vigilante | Chase the marked suspect and box in or ram their car. |
| Van, mail van or box truck | Package delivery | Stop at each marked pickup and drop-off before time runs out. |
| Fire engine | Firefighter | Park close to the fire and hold the handbrake (**Space**, gamepad **A / Cross**, touch **DRIFT**) until it is out. |

### Skitching

Skate up behind a driven car in the same direction at a similar speed. Tap **LB / E** (touch **TOW**) to grab its bumper. You can tap a moment early or hold as you approach. Steer left and right to keep your grip through turns.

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

Find **Hudson Municipal** on the Manhattan waterfront near West 42nd Street or **Palisade Airfield** off River Road in New Jersey. Follow the causeway to the marked bays at the south end of either runway. The Hudson 172 is the easiest plane to learn. The Merlin S-300 turns faster and the Talon J-14 carries unlimited rockets.

| Action | Keyboard and mouse | Controller or touch |
| --- | --- | --- |
| Enter, exit, or bail out mid-air | F | Y |
| Accelerate / slow down | W / S | RT / LT |
| Turn | A / D | Left stick horizontal |
| Climb / dive | Down / Up arrow | Pull back / push forward |
| Brake | Space | A |
| Look around | Mouse | Right stick or drag |
| Fire Talon rockets | Hold left mouse | Hold RB |

Hold the accelerator for automatic takeoff, then pull back to climb over the skyline. Release the controls to level off and maintain speed. For landing, line up with the dashed centerline, slow down, and descend gently with wings level. Brake after touchdown. The Talon never needs to reload. Blasts can damage your own aircraft.

**Paragliding**: Bail out of an aircraft mid-air (`F` / `Y`) or jump from a skyscraper/high drop and press `Space` (`A` on gamepad) to deploy the paraglider. Bank with `A`/`D` (Left Stick), speed up with `W`, flare to land with `S` or `Space` (hold `A` on gamepad), or cut away mid-air with `F` (`Y`).

**Watercraft**: Board moored boats at Hudson Boat Basin, NJ Palisade Marina, the northern NJ cove, or Central Park Pond with `F` (`Y`). Steer and throttle like a car, sound the horn on motorboats with `H` (`B`), and step onto a dock or swim with `F` (`Y`).

### Performance options

**Options** has a frame rate display and an **FPS limit**, which can also be switched off. The game lowers its render resolution when the graphics chip cannot keep up.

## Source Layout

The game is organized into modular files under [`src/`](src/) compiled as **parallel cached translation units** (`core.o`, `audio_dsp.o`, `world_kit.o`, `characters.o`, `vehicle_art.o`, and `gridlock.o`) with automatic `-MMD -MF` header-dependency tracking:

```text
src/
  gridlock.cpp          # Main gameplay translation unit; UI and host too, except in dev builds (tools/build_units.sh)
  game.h                # Everything that the UI and host units know of the game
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

On launch, the benchmark warms up and renders several phases from the same Midtown camera at a fixed resolution. Pass `--adaptive` to use the normal Android dynamic resolution settings. The phases cover an intact street, one rocket, a sustained barrage and recovery. The `GridBench` log reports average FPS, the slowest stretch, frame intervals, fracture cuts, peak moving pieces and pending updates. Pending updates include both queued changes and work in flight.

The game models supports only for damaged structures. The mobile solver limits how many pieces move at once, with a lower limit in lite mode. During large failures it samples exposed surfaces across the falling floors. Heavy pieces can settle into pooled solid rubble away from essential routes. Damage clears after the player leaves the area and looks away. It is never written to saves.

### Linux (Headed & Headless / ASan)

Requires only `g++` (or `clang++`) and Python 3 to build — **no `-dev` packages needed** (loads `libEGL.so.1` and `libSDL2-2.0.so.0` dynamically at runtime). The bundled fonts are embedded directly into the executable, making `linux/build/gridlock` a **single-file portable binary**.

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

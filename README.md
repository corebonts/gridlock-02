# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. The entire game lives in [`gridlock.cpp`](gridlock.cpp). It generates the streets, vehicles, people, sound effects and music at startup.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |

Progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`.

## Run it on Android (ARM64 Native OpenGL ES 3.2 + Gamepad)

This fork adds a native ARM64 Android port compiled AOT with Android NDK Clang (`-O3 -march=armv8.2-a+fp16+dotprod -flto=thin -static-libstdc++`, 16 KB page-aligned), running directly on Android system **OpenGL ES 3.2** drivers with **AAudio** low-latency audio, Adreno TBDR optimizations, and full analog + digital **gamepad** support.

### Download APK

Grab the latest pre-built ARM64 APK directly from GitHub Releases (automatically built on every push to `main`):

- **Direct download:** [gridlock-02-arm64.apk](https://github.com/corebonts/gridlock-02/releases/latest/download/gridlock-02-arm64.apk)
- **All releases:** [GitHub Releases](https://github.com/corebonts/gridlock-02/releases)

### Features on Android

- **Native OpenGL ES 3.2 renderer** with full shaders, cascaded shadows, planar puddle reflections, SSAO, bloom, and dynamic resolution scaling.
- **Gamepad-first UX**: Auto-detects connected controllers and dynamically switches all HUD keycaps, mission hints, control sheets, and menu prompts between gamepad and keyboard/mouse.
- **Auto-show/hide Touch OSD**: Touching the screen during gameplay smoothly reveals a multi-touch virtual gamepad (floating left thumbstick, drag-to-look camera, and context-aware action buttons for on-foot, vehicles, BMX, skateboard, and replay); pressing any gamepad button or moving a stick immediately hides it.
- **Trigger-only throttle & brake**: On gamepad, `RT` / `LT` exclusively handle acceleration/push and braking/reversing on cars, motorcycles, BMX, and skateboards, keeping Left Stick Y free for wheelie/manual balance and air flips.
- **Performance options** (in **Options**, saved to `save.txt`):
  - **Show FPS**: Live FPS, frame time (`ms`), and dynamic render scale overlay.
  - **FPS limit**: `30`, `40`, `60` (default), `90`, `120`, or `UNLIMITED` (vsync off), with precision frame pacing and per-target GPU budgets.

### Build & Deploy (AOT)

Requires Android SDK (`build-tools;36.0.0`, `platforms;android-36`, `ndk;28.2.13676358`), JDK 11+, Python 3, and `adb`.

```sh
./android/build.sh    # Compiles libgridlock.so (ARM64 AOT) and signs android/build/gridlock-02-arm64.apk
./android/deploy.sh   # Installs via adb, triggers full ART AOT (cmd package compile -m speed -f), and launches
```

Progress is saved in `Android/data/com.gridlock02.app/files/save/save.txt`.

### Gamepad Controls

| Input | On Foot | Driving / Moto / BMX | Skateboard |
| --- | --- | --- | --- |
| **Left Stick** | Analog walk / run | Analog steer; up/down for wheelie balance & air flips | Analog carve / spin; up/down for manual balance |
| **Right Stick** | Camera look / aim | Camera look | Camera look |
| **RT / LT (R2 / L2)** | Fire / Aim (lock-on) | Analog gas / brake & reverse | Push / Brake (air: Method / Indy grab + flip modifiers) |
| **A (Cross)** | Jump / climb / vault | Handbrake / BMX bunny hop | Hold & release to ollie |
| **B (Circle)** | Crouch / sneak | Horn / siren (air: trick) | Heelflip (`LT+B`: Hardflip) |
| **X (Square)** | Punch / swing | Interact (air: trick) | Kickflip (`LT+X`: 360 Flip, `RT+X`: Impossible) |
| **Y (Triangle)** | Enter / steal vehicle | Exit vehicle | Step off / take nearby ride |
| **LB / RB** | Skateboard / Interact | Look back / Wheelie & manual | Bumper grab & Shove-it / Manual |
| **L3 / R3** | Sprint / Look back | Horn-siren / Look back | Manual / Step off board |
| **D-Pad** | Up/Down weapons, Left replay, Right camera | Up radio, Down camera, Left replay, Right flip car | Up music, Down camera, Left replay, Right reset |
| **Select / Start** | City map / Pause | City map / Pause | City map / Pause |

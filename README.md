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

This fork adds a native ARM64 Android port compiled AOT with NDK Clang (`-O3 -march=armv8.2-a+fp16+dotprod -flto=thin`), running directly on Android system **OpenGL ES 3.2** drivers with **AAudio** low-latency sound and full analog + digital **gamepad** support.

### Build & Deploy (AOT)

```sh
./android/build.sh    # Builds android/build/gridlock-02-arm64.apk
./android/deploy.sh   # Installs via adb, runs ART AOT (`cmd package compile -m speed -f`), and launches
```

Progress is saved in `Android/data/com.gridlock02.app/files/save/save.txt`.

### Gamepad Controls

| Input | On Foot | Driving / Moto / BMX | Skateboard |
| --- | --- | --- | --- |
| **Left Stick** | Analog walk / run | Analog steer / wheelie balance | Analog carve / push / brake |
| **Right Stick** | Camera look / aim | Camera look | Camera look |
| **R2 / L2** | Fire / Aim (lock-on) | Analog gas / brake & reverse | Push / Brake (air: Method / Indy grab + flip modifiers) |
| **A (Cross)** | Jump / climb / vault | Handbrake / BMX bunny hop | Hold & release to ollie |
| **B (Circle)** | Crouch / sneak | Horn / siren (air: trick) | Heelflip (L2+B: Hardflip) |
| **X (Square)** | Punch / swing | Interact (air: trick) | Kickflip (L2+X: 360 Flip, R2+X: Impossible) |
| **Y (Triangle)** | Enter / steal vehicle | Exit vehicle | Step off / take nearby ride |
| **LB / RB** | Skateboard / Interact | Look back / Wheelie-manual | Bumper grab & Shove-it / Manual |
| **L3 / R3** | Sprint / Look back | Horn-siren / Look back | Manual / Step off board |
| **D-Pad** | Up/Down weapons, Left replay, Right camera | Up radio, Down camera, Left replay, Right flip car | Up music, Down camera, Left replay, Right reset |
| **Select / Start** | City map / Pause | City map / Pause | City map / Pause |

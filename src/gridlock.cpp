// ============================================================================
//  GRIDLOCK '02  -  modular Android ARM64 build (OpenGL ES 3.2 + AAudio)
//
//  Originally created by Bijan Bowen's Claude Opus 5.6 test.
//  Midtown Manhattan in the fall of 2002, a suspension bridge and a piece of New
//  Jersey. Steal any car, ride motorcycles and BMX bikes, skate the old block,
//  wreck soft-body cars, run from the police, or work through nineteen story jobs.
//
//  6-TU build: core.cpp, audio_dsp.cpp, world_kit.cpp, characters.cpp, vehicle_art.cpp and this entry TU.
// ============================================================================

// tools/run_all_tests.sh puts many tests, which all include this, into one program.
#ifndef GRIDLOCK_CPP
#define GRIDLOCK_CPP

#include "core/core.h"
#include "entities/outfit.h"

#include "world/world.inl"
#include "entities/characters.h"
#include "entities/vehicles.inl"
#include "audio/audio.inl"
#include "world/destruction.inl"
#include "gameplay/driving.inl"
#include "gameplay/ai_drivers.inl"
#include <deque>
#include "gameplay/life/crowd_mesh.inl"
#include "gameplay/street_life.inl"
#include "gameplay/faces.inl"
#include "gameplay/police.inl"
#include "gameplay/skating.inl"
#include "gameplay/player.inl"
#include "gameplay/replay_camera.inl"
#include "gameplay/traffic.inl"
#include "gameplay/feature.h"
#include "gameplay/places.inl"
#include "gameplay/features.inl"
#include "ui/selector.h"
#include "gameplay/missions.inl"
#include "gameplay/flight_desk.inl"
#include "ui/ink.inl"
#include "ui/hud.inl"
#include "ui/city_plan.inl"
#include "ui/compass3d.inl"
#include "ui/saves.inl"
#include "ui/front_end.inl"
#include "app/game_loop.inl"
#include "app/input_map.inl"

#ifndef GAME_TEST
#if defined(__ANDROID__)
#include "android/jni/android_main.cpp"
#elif defined(__linux__)
#include "linux/linux_main.cpp"
#endif
#endif

#endif  // GRIDLOCK_CPP

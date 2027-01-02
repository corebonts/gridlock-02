// ============================================================================
//  GRIDLOCK '02  -  modular Android ARM64 build (OpenGL ES 3.2 + AAudio)
//
//  Originally created by Bijan Bowen's Claude Opus 5.6 test.
//  Midtown Manhattan in the fall of 2002, a suspension bridge and a piece of New
//  Jersey. Steal any car, ride motorcycles and BMX bikes, skate the old block,
//  wreck soft-body cars, run from the police, or work through nineteen story jobs.
//
//  Units: core.cpp, audio_dsp.cpp, world_kit.cpp, characters.cpp, vehicle_art.cpp and this one. A development build
//  compiles the menus, the gameplay and the host by themselves (tools/build_units.sh); any other build includes them here.
// ============================================================================

// tools/run_all_tests.sh puts many tests, which all include this, into one program.
#ifndef GRIDLOCK_CPP
#define GRIDLOCK_CPP

#define GRIDLOCK_OWNER  // the shared objects live here, see core/shared.h
#include "game.h"
#include "app/game_loop.cpp"

#ifndef GRIDLOCK_SPLIT  // a development build compiles these by themselves
#include "world/destruction.cpp"
#include "world/fittings.cpp"
#include "world/fracture_runtime.cpp"
#include "world/structure.cpp"
#include "world/world_stream.cpp"
#include "entities/vehicles.cpp"
#include "gameplay/driving.cpp"
#include "gameplay/bikes.cpp"
#include "gameplay/vehicle_draw.cpp"
#include "gameplay/ai_drivers.cpp"
#include "gameplay/replay.cpp"
#include "gameplay/cameras.cpp"
#include "gameplay/moments.cpp"
#include "gameplay/places.cpp"
#include "gameplay/golf_game.cpp"
#include "gameplay/police.cpp"
#include "gameplay/traffic.cpp"
#include "gameplay/player.cpp"
#include "gameplay/skating.cpp"
#include "gameplay/street_life.cpp"
#include "gameplay/life/reactions.cpp"
#include "gameplay/life/pastimes.cpp"
#include "gameplay/life/skaters.cpp"
#include "gameplay/life/golfers.cpp"
#include "gameplay/missions.cpp"
#include "gameplay/story.cpp"
#include "gameplay/cold_front.cpp"
#include "gameplay/side_jobs.cpp"
#include "gameplay/occupants.cpp"
#include "gameplay/metro.cpp"
#include "gameplay/metro_people.cpp"
#include "gameplay/transit.cpp"
#include "gameplay/train_art.cpp"
#include "gameplay/train_wreck.cpp"
#include "ui/ink.cpp"
#include "ui/hud.cpp"
#include "ui/city_plan.cpp"
#include "ui/compass3d.cpp"
#include "ui/saves.cpp"
#include "ui/front_end.cpp"
#include "ui/wardrobe.cpp"
#include "ui/selector.cpp"

#ifdef GRIDLOCK_PROFILE
#include "app/bench.inl"
#endif

#ifndef GAME_TEST
#if defined(__ANDROID__)
#include "android/jni/android_main.cpp"
#elif defined(__linux__)
#include "linux/linux_main.cpp"
#endif
#endif
#endif  // GRIDLOCK_SPLIT

#endif  // GRIDLOCK_CPP

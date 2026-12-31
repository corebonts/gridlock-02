#ifndef GRIDLOCK_GAME_H  // not #pragma once: g++ warns about that in a header it precompiles
#define GRIDLOCK_GAME_H
// Everything that the pieces of the game know of each other. The order matters.
#include "core/core.h"
#include "entities/outfit.h"

#include "world/world.inl"
#include "entities/characters.h"
#include "entities/vehicles.inl"
#include "audio/audio.inl"
#include "world/destruction.inl"
#include "gameplay/driving.inl"
#include "gameplay/bikes.inl"
#include "gameplay/vehicle_draw.inl"
#include "gameplay/ai_drivers.inl"
#include <deque>
#include "gameplay/life/crowd_mesh.inl"
#include "gameplay/street_life.inl"
#include "gameplay/faces.inl"
#include "gameplay/police.inl"
#include "gameplay/skating.inl"
#include "gameplay/player.inl"
#include "gameplay/replay_camera.inl"
#include "gameplay/feature.h"
#include "gameplay/places.inl"
#include "gameplay/features.inl"
#include "ui/selector.h"
#include "gameplay/missions.inl"
#include "gameplay/flight_desk.inl"
#include "ui/ink.h"
#include "ui/hud.h"
#include "ui/city_plan.h"
#include "ui/compass3d.h"
#include "ui/saves.inl"
#include "ui/front_end.h"
#include "app/game_loop.h"
#include "app/input_map.inl"

#endif

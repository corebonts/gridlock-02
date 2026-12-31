#pragma once
// The objects of the game that every part of it reaches: `SHARED Life life;`
//
// A release build and a game test compile the game as one piece (src/gridlock.cpp). A development build compiles
// the menus, most of the gameplay and the host by themselves, so that an edit there takes seconds: GRIDLOCK_SPLIT. All shared objects
// then live in gridlock.o, in the order they always had, and the other pieces only know of them.
#if !defined(GRIDLOCK_SPLIT)
#define SHARED static
#elif defined(GRIDLOCK_OWNER)
#define SHARED
#else
#define SHARED extern
#endif

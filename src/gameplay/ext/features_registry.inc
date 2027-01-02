// ============================================================================
//  GRIDLOCK '02 — Gameplay Feature Registry
//
//  To register a new feature, add ONE line below and its file to features_includes.inc:
//    GRIDLOCK_FEATURE(Type, instance)
//
//  Rules:
//  - The order is the order of steps, map markers and statistics rows.
//  - The saved keys belong to the feature (Type::Saved): never rename or remove one that has been released.
//  - See .agents/skills/gridlock-add-feature/SKILL.md.
// ============================================================================

GRIDLOCK_FEATURE(LostTapes, lostTapes)
GRIDLOCK_FEATURE(Homes, homes)
GRIDLOCK_FEATURE(FreeroamStunts, freeroam)
GRIDLOCK_FEATURE(MetroRider, metroRider)
GRIDLOCK_FEATURE(Relics, relics)
GRIDLOCK_FEATURE(GolfGame, golf)
GRIDLOCK_FEATURE(FlightSchool, flights)

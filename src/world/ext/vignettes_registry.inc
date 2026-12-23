// ============================================================================
//  GRIDLOCK '02 — Extension Street Vignette Registry
//
//  Vignettes add localized details (pocket plazas, sidewalk stalls, park
//  pavilions, pier decks, NJ overlooks) without replacing a full city block.
//
//  To register a new vignette, add ONE line below:
//    GRIDLOCK_EXT_VIGNETTE(slug, ZONE, anchorX, anchorZ, radius)
//
//  Zones: VZ_BLOCK, VZ_PARK, VZ_SHORE, VZ_EAST, VZ_JERSEY
//  Use `python3 tools/gridlock_kit.py scaffold vignette <slug> ...`
// ============================================================================
GRIDLOCK_EXT_VIGNETTE(last_move, VZ_PARK, 484.00f, -1039.00f, 7.0f)
GRIDLOCK_EXT_VIGNETTE(night_shift, VZ_JERSEY, -1264.00f, 588.00f, 15.0f)

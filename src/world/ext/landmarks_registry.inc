// ============================================================================
//  GRIDLOCK '02 — Extension Landmark Registry
//
//  To register a new landmark, add ONE line below:
//    GRIDLOCK_EXT_LANDMARK(ENUM_ID, slug, AV, ST, AV_SPAN, ST_SPAN, "MAP LABEL", MAP_TIER)
//
//  Where:
//    - ENUM_ID:   unique enum constant starting with BK_EXT_
//    - slug:      lowercase identifier matching src/world/ext/lm_<slug>.inl
//    - AV, ST:    southwest anchor block (e.g. A10, 48 -> 10th-9th Ave, 48th-49th St)
//    - AV_SPAN:   number of avenue blocks wide (usually 1)
//    - ST_SPAN:   number of street blocks tall northwards (usually 1)
//    - MAP LABEL: short uppercase label shown on the city map
//    - MAP_TIER:  0 = major landmark label, 1 = secondary landmark label
//
//  Use `python3 tools/gridlock_kit.py check-block <AV> <ST>` and
//      `python3 tools/gridlock_kit.py scaffold landmark <slug> ...`
// ============================================================================

GRIDLOCK_EXT_LANDMARK(BK_EXT_CLINTON_FIREHOUSE, clinton_firehouse, A10, 48, 1, 1, "ENGINE 48 PLAZA", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_KINGSWELL_GRAND, kingswell_grand, APARK, 49, 1, 1, "KINGSWELL GRAND", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_EAST_CLOCK, east_clock, A3, 48, 1, 1, "EAST SIDE CLOCKTOWER", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_DAILY_GLOBE, daily_globe, A3, 42, 1, 1, "DAILY GLOBE", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_TUDOR_OVERLOOK, tudor_overlook, A2, 42, 1, 1, "TUDOR OVERLOOK", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_DIAMOND_ARCADE, diamond_arcade, A6, 47, 1, 1, "DIAMOND ARCADE", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_ATLANTIC_CROWN, atlantic_crown, A6, 51, 1, 1, "ATLANTIC CROWN", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_BROADCAST_TOWER, broadcast_tower, A11, 46, 1, 1, "MANHATTAN BROADCAST TOWER", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_NINTH_MARKET, ninth_market, A9, 48, 1, 1, "NINTH MARKET", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_WATERFALL_COURT, waterfall_court, A5, 52, 1, 1, "WATERFALL COURT", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_PIECE_GOODS, piece_goods, A9, 37, 1, 1, "PIECE GOODS", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_WEST_DEPOT, west_depot, A11, 41, 1, 1, "WEST SIDE DEPOT", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_METRO_GENERAL, metro_general, A3, 37, 1, 1, "METROPOLITAN GENERAL", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_EAST_STEAM, east_steam, A2, 37, 1, 1, "EAST SIDE STEAM", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_LINCOLN_ARTS, lincoln_arts, A10, 62, 1, 1, "LINCOLN ARTS PLAZA", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_NORTH_GALLERY, north_gallery, A5, 62, 1, 1, "NORTH GALLERY", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_HAMILTON_HALL, hamilton_hall, A6, 69, 1, 1, "HAMILTON HALL", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_LANTERN_MARKET, lantern_market, A5, 33, 3, 1, "LANTERN MARKET", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_HUDSON_FREIGHT, hudson_freight, A11, 33, 2, 1, "HUDSON FREIGHT", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_JERSEY_TUNNEL, jersey_tunnel, A12, 33, 1, 1, "PALISADE TUNNEL", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_JADE_COURT, jade_court, AMAD, 30, 1, 1, "JADE COURT", 0)
GRIDLOCK_EXT_LANDMARK(BK_EXT_PACIFIC_IMPORTS, pacific_imports, A11, 31, 1, 1, "PACIFIC IMPORTS", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_SOUTH_BANKS, south_banks, APARK, 26, 1, 1, "SOUTH BANKS PLAZA", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_LEXINGTON_MANSION, lexington_mansion, ALEX, 68, 1, 1, "LEXINGTON HOUSE", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_ASHFORD_MANSION, ashford_mansion, A9, 63, 1, 1, "ASHFORD HALL", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_FIFTH_MANSION, fifth_mansion, A5, 65, 1, 1, "FIFTH AVENUE COURT", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_HEAVY_LIFT, heavy_lift, A7, 70, 1, 1, "HAMILTON HOIST", 1)
GRIDLOCK_EXT_LANDMARK(BK_EXT_SPECIAL_DELIVERY, special_delivery, A6, 25, 1, 1, "VILLAGE FREIGHT", 1)
